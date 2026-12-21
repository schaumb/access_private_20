// One test per issue of https://github.com/schaumb/access_private_20/issues
#include "../include/access_private.hpp"
#include "../include/overload.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// variadic: the commas of accessor<"name", Class> are not for the macro
#define ASSERT(...)                                                            \
  do                                                                           \
    if (!(__VA_ARGS__)) {                                                      \
      printf("Assertion failure %s:%d ASSERT(%s)\n", __FILE__, __LINE__,       \
             #__VA_ARGS__);                                                    \
      abort();                                                                 \
    }                                                                          \
  while (0)

// the Visual Studio compiler itself: clang says _MSC_VER too when it stands in for it
#if defined(_MSC_VER) && !defined(__clang__)
#define VISUAL_STUDIO 1
#else
#define VISUAL_STUDIO 0
#endif

#if not defined(__clang__) and defined(__GNUC__)
#define GCC 1
#else
#define GCC 0
#endif

// GCC before 13.2 does not take a static member function as a template argument the way the others do
#if not GCC || __GNUC__ > 13 || (__GNUC__ == 13 && __GNUC_MINOR__ >= 2)
#define HAS_STATIC_MEMBER_FUNCTION 1
#else
#define HAS_STATIC_MEMBER_FUNCTION 0
#endif

using access_private::accessor;
using access_private::vararg;

// ---------------------------------------------------------------------------
// #13 Not working for Bit Field member
// ---------------------------------------------------------------------------

class Flags {
  unsigned char m_i : 1;
  unsigned char m_rest : 7;
  const unsigned m_c : 3;
  bool m_b : 1;

public:
  constexpr Flags() : m_i{1}, m_rest{42}, m_c{5}, m_b{true} {}
  constexpr int rest() const { return m_rest; }
  constexpr bool b() const { return m_b; }
};

class MoreFlags : Flags {};

#if not VISUAL_STUDIO
// #8: the macros are fine out of the namespace too
bit_field_accessor(Flags, m_i);
bit_field_accessor(Flags, m_rest);

namespace access_private {
  bit_field_accessor(Flags, m_c);
  bit_field_accessor(Flags, m_b);
}

void test_bit_field() {
  Flags f;
  unsigned char i = accessor<"m_i">(f);
  ASSERT(i == 1);

  accessor<"m_i">(f) = 0;
  ASSERT(accessor<"m_i">(f) == 0);

  accessor<"m_rest">(f) = 100;
  ASSERT(f.rest() == 100);

  // a bit field keeps as many bits as it has
  accessor<"m_rest">(f) = 255;
  ASSERT(accessor<"m_rest">(f) == 127);

  accessor<"m_b">(&f) = false;
  ASSERT(!f.b());

  // like a reference
  Flags g;
  accessor<"m_rest">(g) = accessor<"m_rest">(f);
  ASSERT(g.rest() == 127);
  auto ref = accessor<"m_rest">(g);
  ref = 3;
  ASSERT(g.rest() == 3);

  // read only: const object, const bit field
  const Flags cf;
  ASSERT(accessor<"m_rest">(cf) == 42);
  ASSERT(accessor<"m_c">(f) == 5);
  static_assert(std::is_assignable_v<decltype(accessor<"m_rest">(f)), int>);
  static_assert(!std::is_assignable_v<decltype(accessor<"m_rest">(cf)), int>);
  static_assert(!std::is_assignable_v<decltype(accessor<"m_c">(f)), int>);

  constexpr Flags cx;
  static_assert(accessor<"m_rest">(cx) == 42);
  static_assert(accessor<"m_b">(cx));

  // and behind a private base class
  MoreFlags more;
  accessor<"m_rest">(more) = 11;
  ASSERT(accessor<"m_rest">(more) == 11);
}
#else
void test_bit_field() {}
#endif

// ---------------------------------------------------------------------------
// #2 overload by vararg (...)
// ---------------------------------------------------------------------------

class Variadic {
  static int sum_of(int n, va_list list) {
    int res = 0;
    for (int i = 0; i < n; ++i)
      res += va_arg(list, int);
    return res;
  }

  int f(int) { return -1; }
  int f(int n, ...) {
    va_list list;
    va_start(list, n);
    int res = sum_of(n, list);
    va_end(list);
    return res;
  }

  static int s(int) { return -1; }
  static int s(int n, ...) {
    va_list list;
    va_start(list, n);
    int res = sum_of(n, list);
    va_end(list);
    return res;
  }

  int only(int n, ...) const noexcept {
    va_list list;
    va_start(list, n);
    int res = sum_of(n, list);
    va_end(list);
    return res;
  }
};

namespace access_private {
#if GCC
  // gcc does not tell f(int) from f(int, ...) when it deduces from the overloaded name
  // (the ellipsis is lost in the deduction), so the type has to be written out.
  template struct access<static_cast<int (Variadic::*)(int)>(&Variadic::f)>;
  template struct access<static_cast<int (Variadic::*)(int, ...)>(&Variadic::f)>;
#if HAS_STATIC_MEMBER_FUNCTION
  template struct access<static_cast<int (*)(int)>(&Variadic::s), Variadic>;
  template struct access<static_cast<int (*)(int, ...)>(&Variadic::s), Variadic>;
#endif
#else
  template struct access<overload<int>(&Variadic::f)>;
  template struct access<vararg_overload<int>(&Variadic::f)>;
  template struct access<overload<int>(&Variadic::s), Variadic>;
  // the same as vararg_overload<int>
  template struct access<man_overload<acc::vararg, int>(&Variadic::s), Variadic>;
#endif
  template struct access<&Variadic::only>;
}

void test_vararg_overload() {
  Variadic v;

  // both take (int): the function without the ellipsis is the closer one
  ASSERT(accessor<"f">(v, 2) == -1);
  // only the variadic one takes more
  ASSERT(accessor<"f">(v, 2, 10, 20) == 30);
  // vararg after the name is the variadic one by hand: f(0) is f(int) without it
  ASSERT(accessor<"f">(v, 0) == -1);
  ASSERT((accessor<"f", vararg>(v, 0) == 0));
  ASSERT((accessor<"f", vararg>(v, 3, 1, 2, 3) == 6));
  ASSERT((accessor<"f", vararg>(&v, 1, 5) == 5));
  static_assert(noexcept(accessor<"only", vararg>(v, 0)));
  // the object and the parameters may follow it, as they do without it
  ASSERT((accessor<"f", vararg, Variadic&, int>(v, 0) == 0));
  ASSERT((accessor<"f", vararg, Variadic*, int>(&v, 2, 10, 20) == 30));
  ASSERT(accessor<"f">(&v, 1, 5) == 5);

  // with the parameters written out
  ASSERT((accessor<"f", Variadic&, int>(v, 2) == -1));
  ASSERT((accessor<"f", Variadic&, int>(v, 2, 10, 20) == 30));

#if HAS_STATIC_MEMBER_FUNCTION
  ASSERT(accessor<"s", Variadic>(2) == -1);
  ASSERT(accessor<"s", Variadic>(2, 10, 20) == 30);
  ASSERT((accessor<"s", vararg, Variadic>(0) == 0));
  ASSERT((accessor<"s", vararg, Variadic>(2, 10, 20) == 30));
  ASSERT((accessor<"s", vararg, Variadic, int>(0) == 0));
  ASSERT((accessor<"s", Variadic, int>(2, 10, 20) == 30));
#endif

  // a single variadic function needs neither the vararg nor the parameters
  ASSERT(accessor<"only">(v, 2, 3, 4) == 7);
  ASSERT(accessor<"only">(v, 0) == 0);
  static_assert(noexcept(accessor<"only">(v, 2, 3, 4)));
}

// f(int, double) next to f(int, ...): the ellipsis is the last choice of the compiler
class Ranked {
  int f(int, double) { return 1; }
  int f(int, ...) { return 2; }
  static int s(int, double) { return 1; }
  static int s(int, ...) { return 2; }
};

// the same with public members: the accessor has to pick what the compiler picks
struct PublicRanked {
  int f(int, double) { return 1; }
  int f(int, ...) { return 2; }
  static int s(int, double) { return 1; }
  static int s(int, ...) { return 2; }
};

namespace access_private {
  template struct access<static_cast<int (Ranked::*)(int, double)>(&Ranked::f)>;
  template struct access<static_cast<int (Ranked::*)(int, ...)>(&Ranked::f)>;
#if HAS_STATIC_MEMBER_FUNCTION
  template struct access<static_cast<int (*)(int, double)>(&Ranked::s), Ranked>;
  template struct access<static_cast<int (*)(int, ...)>(&Ranked::s), Ranked>;
#endif
}

void test_vararg_ranking() {
  Ranked r;
  PublicRanked p;

  // int to double is a conversion to a parameter: that is better than the ellipsis
  ASSERT(p.f(1, 1) == 1);
  ASSERT(accessor<"f">(r, 1, 1) == 1);
  ASSERT(accessor<"f">(r, 1, 1.5) == p.f(1, 1.5));
  // nothing converts a string literal to double, and f(int, double) does not take one argument
  ASSERT(accessor<"f">(r, 1, "text") == p.f(1, "text"));
  ASSERT(accessor<"f">(r, 1) == p.f(1));
  ASSERT(accessor<"f">(r, 1, 2, 3) == p.f(1, 2, 3));
  // by hand it is the variadic one for any arguments
  ASSERT((accessor<"f", vararg>(r, 1, 1) == 2));

#if HAS_STATIC_MEMBER_FUNCTION
  ASSERT(accessor<"s", Ranked>(1, 1) == PublicRanked::s(1, 1));
  ASSERT(accessor<"s", Ranked>(1, 1.5) == PublicRanked::s(1, 1.5));
  ASSERT(accessor<"s", Ranked>(1, "text") == PublicRanked::s(1, "text"));
  ASSERT(accessor<"s", Ranked>(1) == PublicRanked::s(1));
  ASSERT((accessor<"s", vararg, Ranked>(1, 1) == 2));
#endif
}

// ---------------------------------------------------------------------------
// #6 Handle not exact but implicit constructible arguments (without dev action)
// ---------------------------------------------------------------------------

// a parameter that can be copied, but not moved
struct CopyOnly {
  CopyOnly() = default;
  CopyOnly(const CopyOnly &) = default;
  CopyOnly(CopyOnly &&) = delete;
};

// a parameter whose copy may throw
struct Thrower {
  Thrower() = default;
  Thrower(const Thrower &) noexcept(false) {}
  Thrower(Thrower &&) noexcept = default;
};

class Convert {
  int twice(int x) { return 2 * x; }
  double half(double d) const { return d / 2; }
  std::size_t len(const std::string &s) const { return s.size(); }
  int pick(long) { return 1; }
  int pick(double) { return 2; }
  int pick(const std::string &) { return 3; }
  void quiet(long) noexcept {}
  void loud(long) {}
  int counted(int &x) { return ++x; }
  int copied(CopyOnly) { return 1; }
  void careful(Thrower) noexcept {}
  static int static_copied(CopyOnly) { return 2; }
  static long sum(int a, long b) { return a + b; }
  static std::string cat(std::string a, const std::string &b) { return a + b; }
};

namespace access_private {
  template struct access<&Convert::twice>;
  template struct access<&Convert::half>;
  template struct access<&Convert::len>;
  template struct access<overload<long>(&Convert::pick)>;
  template struct access<overload<double>(&Convert::pick)>;
  template struct access<overload<const std::string &>(&Convert::pick)>;
  template struct access<&Convert::quiet>;
  template struct access<&Convert::loud>;
  template struct access<&Convert::counted>;
  template struct access<&Convert::copied>;
  template struct access<&Convert::careful>;
#if HAS_STATIC_MEMBER_FUNCTION
  template struct access<&Convert::static_copied, Convert>;
  template struct access<&Convert::sum, Convert>;
  template struct access<&Convert::cat, Convert>;
#else
  call_static_function_with(Convert, sum, int, long);
  call_static_function_with(Convert, cat, std::string, const std::string &);
#endif
}

void test_implicit_arguments() {
  Convert c;
  int three = 3;
  short small = 4;

  ASSERT(accessor<"twice">(c, three) == 6);  // int & to int
  ASSERT(accessor<"twice">(c, small) == 8);  // short to int
  ASSERT(accessor<"twice">(&c, 'a') == 2 * 'a');
  ASSERT(accessor<"twice">(Convert{}, small) == 8);

  // float to double, and a const member function of an object that is not const
  ASSERT(accessor<"half">(c, 3.0f) == 1.5);
  // a temporary std::string is made
  ASSERT(accessor<"len">(c, "hello") == 5);

  // overload resolution, as if it was c.pick(...)
  ASSERT(accessor<"pick">(c, 1L) == 1);
  ASSERT(accessor<"pick">(c, 1.5f) == 2);
  ASSERT(accessor<"pick">(c, "text") == 3);

  // an overload by hand: the parameters are the ones of the function, the arguments are converted
  ASSERT((accessor<"pick", Convert&, long>(c, 'a') == 1));
  ASSERT((accessor<"pick", Convert&, double>(c, 1) == 2));
  ASSERT((accessor<"pick", Convert*, const std::string &>(&c, "text") == 3));
  // and so is the object: half is a const member function
  ASSERT((accessor<"half", Convert&, double>(c, 3.0f) == 1.5));

  // the noexcept of the function is kept
  static_assert(noexcept(accessor<"quiet">(c, three)));
  static_assert(!noexcept(accessor<"loud">(c, three)));

  // a reference parameter still gets the object itself
  ASSERT(accessor<"counted">(c, three) == 4);
  ASSERT(three == 4);

  ASSERT(accessor<"sum", Convert>(1, 2) == 3);
  ASSERT(accessor<"sum", Convert>(small, 'a') == 4 + 'a');
  ASSERT(accessor<"cat", Convert>("Hello", "World") == "HelloWorld");

  // The arguments get to the function as the caller gave them: an lvalue is copied once, into the
  // parameter. A CopyOnly cannot be moved, so one more copy on the way would not even compile.
  CopyOnly copy_only;
  ASSERT(accessor<"copied">(c, copy_only) == 1);
#if HAS_STATIC_MEMBER_FUNCTION
  ASSERT(accessor<"static_copied", Convert>(copy_only) == 2);
#endif

  // noexcept is the one of the whole call, with the making of the parameters: careful() is
  // noexcept, but the copy of a Thrower into its parameter may throw, and its move does not
  Thrower thrower;
  static_assert(!noexcept(accessor<"careful">(c, thrower)));
  static_assert(noexcept(accessor<"careful">(c, std::move(thrower))));
}

// ---------------------------------------------------------------------------
// #9 Cannot able to get private member behind base class
// ---------------------------------------------------------------------------

class Root {
  int in_root = 7;
  int shadowed = 1;
  int root_fn(int x) const { return x + in_root; }
};

class Middle : Root {
  int shadowed = 2;
};

class Leaf : public Middle {};

struct Other {
  int unrelated = 0;
};

class Multi : Other, Leaf {};

namespace access_private {
  // Leaf::in_root is int Root::*: nothing in it tells about Leaf
  template struct access<&Leaf::in_root>;
  template struct access<&Root::root_fn>;
  template struct access<&Root::shadowed>;
  template struct access<&Middle::shadowed>;
}

void test_member_behind_base() {
  Leaf l;
  ASSERT(accessor<"in_root">(l) == 7);
  accessor<"in_root">(l) = 9;
  ASSERT(accessor<"in_root">(&l) == 9);

  static_assert(std::is_same_v<decltype(accessor<"in_root">(l)), int &>);
  static_assert(std::is_same_v<decltype(accessor<"in_root">(std::as_const(l))), const int &>);
  static_assert(std::is_same_v<decltype(accessor<"in_root">(Leaf{})), int &&>);
  static_assert(std::is_same_v<decltype(accessor<"in_root">(&l)), int &>);

  // a member function behind the private base, with an argument to convert on the way
  ASSERT(accessor<"root_fn">(l, 'a') == 'a' + 9);

  // the name is found where the compiler finds it: Middle::shadowed hides Root::shadowed
  Root r;
  Middle m;
  ASSERT(accessor<"shadowed">(r) == 1);
  ASSERT(accessor<"shadowed">(m) == 2);
  ASSERT(accessor<"shadowed">(l) == 2);

  // more base classes
  Multi multi;
  ASSERT(accessor<"in_root">(multi) == 7);
  ASSERT(accessor<"shadowed">(multi) == 2);

  constexpr Leaf cl{};
  static_assert(accessor<"in_root">(cl) == 7);

  // Root is not at the start of Multi. The way to it is the base class conversion, which moves the
  // pointer to the Root part. It is not a reinterpret_cast: that would keep the address, read the
  // member of Other, and it would not be a constant expression.
  constexpr Multi cm{};
  static_assert(accessor<"in_root">(cm) == 7);
  ASSERT(static_cast<void *>(&accessor<"in_root">(multi)) != static_cast<void *>(&multi));
}

#ifdef __GLIBCXX__
// the example of the issue
using VD = std::variant<double, std::string_view>;
template struct access_private::access<&VD::_M_index>;

void test_variant_index() {
  VD vd{std::string_view{"text"}};
  ASSERT(accessor<"_M_index">(vd) == 1);
  vd = 1.5;
  ASSERT(accessor<"_M_index">(vd) == 0);
}
#else
void test_variant_index() {}
#endif

// the private base class itself
template struct access_private::access<private_base(Leaf, Root)>;
template struct access_private::access<private_base(Middle, Root), void, "root">;

constexpr bool constexpr_base = [] {
  Leaf l;
  Root *root = accessor<"Root">(&l);
  return root != nullptr;
}();
static_assert(constexpr_base);

// the base class that is not the first one: the pointer is moved, at compile time too
template struct access_private::access<private_base(Multi, Leaf)>;

constexpr int through_second_base = [] {
  Multi multi;
  Leaf *leaf = accessor<"Leaf">(&multi);
  return accessor<"in_root">(*leaf);
}();
static_assert(through_second_base == 7);

void test_private_base() {
  Leaf l;
  Root *root = accessor<"Root">(&l);
  ASSERT(accessor<"in_root">(*root) == 7);
  accessor<"in_root">(*root) = 70;
  ASSERT(accessor<"in_root">(l) == 70);

  Middle m;
  Root *renamed = accessor<"root">(&m);
  ASSERT(&accessor<"in_root">(m) == &accessor<"in_root">(*renamed));

  Multi multi;
  Leaf *leaf = accessor<"Leaf">(&multi);
  ASSERT(static_cast<void *>(leaf) != static_cast<void *>(&multi));
  ASSERT(&accessor<"in_root">(*leaf) == &accessor<"in_root">(multi));
}

// ---------------------------------------------------------------------------
// #11 Type conversion accessor
// ---------------------------------------------------------------------------

template<class T>
struct Box {
  T value;
};

class Wrapper {
  std::vector<int> v{1, 2, 3};
  Box<int> box{4};

  operator std::vector<int>() const { return v; }
  operator const std::vector<int> &() const { return v; }
  operator Box<int> &&() { return std::move(box); }
  operator int *() { return v.data(); }
  explicit operator bool() const noexcept { return !v.empty(); }
};

class Wrapped : Wrapper {};

namespace access_private {
  using access_private::conversion_accessor;

  // none of these types has a name to give to accessor<"...">: there is no need for one
  template struct access<(&Wrapper::operator std::vector<int>)>;
  template struct access<(&Wrapper::operator const std::vector<int> &)>;
  template struct access<(&Wrapper::operator Box<int> &&)>;
  template struct access<&Wrapper::operator int *>;
  template struct access<&Wrapper::operator bool>;
}

void test_conversion_accessor() {
  using access_private::conversion_accessor;

  Wrapper w;
  std::vector<int> copy = conversion_accessor<std::vector<int>>(w);
  ASSERT(copy.size() == 3);

  const std::vector<int> &ref = conversion_accessor<const std::vector<int> &>(w);
  ASSERT(ref.data() != copy.data());
  ASSERT(ref.data() == conversion_accessor<int *>(w));

  static_assert(std::is_same_v<decltype(conversion_accessor<Box<int> &&>(w)), Box<int> &&>);
  ASSERT(conversion_accessor<Box<int> &&>(w).value == 4);

  ASSERT(conversion_accessor<bool>(w));
  ASSERT(conversion_accessor<bool>(std::as_const(w)));
  ASSERT(conversion_accessor<bool>(&w));
  ASSERT(conversion_accessor<bool>(Wrapper{}));
  static_assert(noexcept(conversion_accessor<bool>(w)));

  // the name of the type is still there, when the type has one
  ASSERT(accessor<"bool">(w));

  // and behind a private base class
  Wrapped wrapped;
  ASSERT(conversion_accessor<std::vector<int>>(wrapped).size() == 3);
}

// ---------------------------------------------------------------------------
// #8 Remove namespace dependency on macro definitions
// ---------------------------------------------------------------------------

class Macros {
  int value;
  explicit Macros(int value) : value{value} {}
  ~Macros() = default;

  int def(int a, int b = 10) const { return value + a + b; }
  static int sdef(int a = 5) { return a; }
};

auto lambda = [captured = 12, other = 30] { return captured + other; };

// all of these are in the global namespace
#if not VISUAL_STUDIO
template struct access_private::access<constructor(Macros, int), Macros>;
template struct access_private::access<constructing_at(Macros, int), Macros>;
template struct access_private::access<destructing_at(Macros), Macros>;
call_member_function_with(Macros, def, int);
call_member_function_with(Macros, def, int, int);
call_static_function_with(Macros, sdef);
call_static_function_with(Macros, sdef, int);
#endif
#ifndef __clang__
lambda_member_accessor(decltype(lambda), captured);
#endif

void test_macros_out_of_namespace() {
#if not VISUAL_STUDIO
  union Storage {
    char c;
    Macros m;
    Storage() : c{} {}
    ~Storage() {}
  } storage;

  Macros &m = accessor<"Macros", Macros>(&storage.m, 100);
  ASSERT(accessor<"def">(m, 1) == 111);
  ASSERT(accessor<"def">(m, 1, 2) == 103);
  ASSERT(accessor<"sdef", Macros>() == 5);
  ASSERT(accessor<"sdef", Macros>(6) == 6);
  accessor<"~Macros", Macros>(m);
#endif
  ASSERT(lambda() == 42);
#ifndef __clang__
  ASSERT(accessor<"captured">(lambda) == 12);
#endif
}

int main() {
  test_bit_field();
  test_vararg_overload();
  test_vararg_ranking();
  test_implicit_arguments();
  test_member_behind_base();
  test_variant_index();
  test_private_base();
  test_conversion_accessor();
  test_macros_out_of_namespace();
  printf("OK\n");
  return 0;
}
