// Overloaded operator() and operator[], with what C++23 added to them:
// static operator(), static operator[] and operator[] with any number of parameters.
#include "../include/access_private.hpp"
#include "../include/overload.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

#define ASSERT(...)                                                            \
  do                                                                           \
    if (!(__VA_ARGS__)) {                                                      \
      printf("Assertion failure %s:%d ASSERT(%s)\n", __FILE__, __LINE__,       \
             #__VA_ARGS__);                                                    \
      abort();                                                                 \
    }                                                                          \
  while (0)

// GCC before 13.2 does not take a static member function as a template argument the way the others do
#if defined(__clang__) || defined(_MSC_VER)
#define HAS_STATIC_MEMBER_FUNCTION 1
#elif defined(__GNUC__)
#if __GNUC__ > 13 || (__GNUC__ == 13 && __GNUC_MINOR__ >= 2)
#define HAS_STATIC_MEMBER_FUNCTION 1
#else
#define HAS_STATIC_MEMBER_FUNCTION 0
#endif
#endif

// The C++23 part is compiled in a C++23 mode only (clang knows some of it earlier, with a warning)
#if defined(_MSVC_LANG)
#define CPP23 (_MSVC_LANG > 202002L)
#else
#define CPP23 (__cplusplus > 202002L)
#endif

#if not defined(__clang__) and defined(__GNUC__)
#define GCC 1
#else
#define GCC 0
#endif

using access_private::accessor;

// ---------------------------------------------------------------------------
// overloads of the operators of an object
// ---------------------------------------------------------------------------

class Call {
  int operator()(int) { return 1; }
  int operator()(double) const { return 2; }
  int operator()(int, int) & { return 3; }
  int operator()(const std::string &) && { return 4; }
  int operator()() const noexcept { return 5; }

  int operator[](int) { return 11; }
  int operator[](const std::string &) const { return 12; }
};

// the same with public members: the accessor has to take a call exactly when the compiler takes it
struct PublicCall {
  int operator()(int) { return 1; }
  int operator()(double) const { return 2; }
  int operator()(int, int) & { return 3; }
  int operator()(const std::string &) && { return 4; }
  int operator()() const noexcept { return 5; }
};

namespace access_private {
  template struct access<overload<int>(&Call::operator())>;
  template struct access<overload<double>(&Call::operator())>;
  template struct access<man_overload<acc{}, int, int>(&Call::operator())>;
  template struct access<man_overload<acc::rvalue, const std::string &>(&Call::operator())>;
  template struct access<overload<>(&Call::operator())>;

  template struct access<overload<int>(&Call::operator[])>;
  template struct access<overload<const std::string &>(&Call::operator[])>;
}

template<class Object, class ...Args>
concept by_accessor = requires { accessor<"()">(std::declval<Object>(), std::declval<Args>()...); };
template<class Object, class ...Args>
concept by_compiler = requires { std::declval<Object>()(std::declval<Args>()...); };
template<class Object, class Public, class ...Args>
concept same_answer = by_accessor<Object, Args...> == by_compiler<Public, Args...>;

void test_overloaded_operators() {
  Call c;
  const Call cc;

  ASSERT(accessor<"()">(c, 1) == 1);
  ASSERT(accessor<"()">(c, 'a') == 1);
  ASSERT(accessor<"()">(cc, 1) == 2);    // only the const one is there for a const object
  ASSERT(accessor<"()">(cc, 1.5f) == 2);
  ASSERT(accessor<"()">(c, 1, 2) == 3);
  ASSERT(accessor<"()">(Call{}, "text") == 4);
  ASSERT(accessor<"()">(c) == 5);
  ASSERT(accessor<"()">(&c, 1) == 1);
  static_assert(noexcept(accessor<"()">(cc)));
  static_assert(!noexcept(accessor<"()">(c, 1)));

  // c(1.5) is ambiguous for the compiler: (int) is the better one for the object, (double) const
  // for the argument. It is ambiguous for the accessor too.
  static_assert(!by_compiler<PublicCall &, double>);
  static_assert(!by_accessor<Call &, double>);

  static_assert(same_answer<Call &, PublicCall &, int>);
  static_assert(same_answer<const Call &, PublicCall const &, int>);
  static_assert(same_answer<Call &, PublicCall &, float>);
  static_assert(same_answer<const Call &, const PublicCall &, float>);
  static_assert(same_answer<Call &, PublicCall &, int, int>);
  static_assert(same_answer<Call, PublicCall, int, int>);              // & only: not for an rvalue
  static_assert(same_answer<const Call &, const PublicCall &, int, int>);
  static_assert(same_answer<Call, PublicCall, const char *>);
  static_assert(same_answer<Call &, PublicCall &, const char *>);      // && only: not for an lvalue
  static_assert(same_answer<Call &, PublicCall &>);
  static_assert(same_answer<const Call &, const PublicCall &>);
  static_assert(same_answer<Call &, PublicCall &, int, int, int>);     // no such overload

  ASSERT(accessor<"[]">(c, 1) == 11);
  ASSERT(accessor<"[]">(c, "key") == 12);
  ASSERT(accessor<"[]">(cc, "key") == 12);
}

// ---------------------------------------------------------------------------
// operator() with an ellipsis
// ---------------------------------------------------------------------------

class Variadic {
  int operator()(int) { return -1; }
  int operator()(int n, ...) {
    va_list list;
    va_start(list, n);
    int res = 0;
    for (int i = 0; i < n; ++i)
      res += va_arg(list, int);
    va_end(list);
    return res;
  }
};

namespace access_private {
#if GCC
  // gcc does not tell (int) from (int, ...) when it deduces from the overloaded name
  template struct access<static_cast<int (Variadic::*)(int)>(&Variadic::operator())>;
  template struct access<static_cast<int (Variadic::*)(int, ...)>(&Variadic::operator())>;
#else
  template struct access<overload<int>(&Variadic::operator())>;
  template struct access<vararg_overload<int>(&Variadic::operator())>;
#endif
}

void test_variadic_operator() {
  Variadic v;
  ASSERT(accessor<"()">(v, 2) == -1);
  ASSERT(accessor<"()">(v, 2, 10, 20) == 30);
  ASSERT(accessor<"()...">(v, 0) == 0);
}

// ---------------------------------------------------------------------------
// noexcept of an overloaded static function
// ---------------------------------------------------------------------------

#if HAS_STATIC_MEMBER_FUNCTION
class Quiet {
  static int f(int) noexcept { return 1; }
  static int f(int, int) { return 2; }
};

namespace access_private {
  template struct access<overload<int>(&Quiet::f), Quiet>;
  template struct access<overload<int, int>(&Quiet::f), Quiet>;
}

void test_static_noexcept() {
  ASSERT(accessor<"f", Quiet>(1) == 1);
  ASSERT(accessor<"f", Quiet>(1, 2) == 2);
  static_assert(noexcept(accessor<"f", Quiet>(1)));
  static_assert(noexcept(accessor<"f", Quiet>('a')));
  static_assert(!noexcept(accessor<"f", Quiet>(1, 2)));
}
#else
void test_static_noexcept() {}
#endif

// ---------------------------------------------------------------------------
// C++23
// ---------------------------------------------------------------------------

#if CPP23 && defined(__cpp_multidimensional_subscript)
class Grid {
  int operator[](int) const { return 1; }
  int operator[](int, int) const { return 2; }
  int operator[](int, int, int) { return 3; }
  int operator[]() const { return 0; }
};

namespace access_private {
  template struct access<overload<int>(&Grid::operator[])>;
  template struct access<overload<int, int>(&Grid::operator[])>;
  template struct access<overload<int, int, int>(&Grid::operator[])>;
  template struct access<overload<>(&Grid::operator[])>;
}

void test_subscript_with_more_parameters() {
  Grid g;
  const Grid cg;
  ASSERT(accessor<"[]">(g, 1) == 1);
  ASSERT(accessor<"[]">(g, 1, 2) == 2);
  ASSERT(accessor<"[]">(g, 1, 2, 3) == 3);
  ASSERT(accessor<"[]">(g) == 0);
  ASSERT(accessor<"[]">(cg, 'a', 2L) == 2);
  printf("operator[] with more parameters: tested\n");
}
#else
void test_subscript_with_more_parameters() {}
#endif

#if CPP23 && defined(__cpp_static_call_operator)
class Static {
  static int operator()(int) { return 41; }
  static int operator()(int, int) noexcept { return 42; }
  static int operator()(const std::string &) { return 43; }
};

// static and not static in one class
class Mixed {
  static int operator()(int) { return 51; }
  int operator()(double) const { return 52; }
  int operator()(int, int) { return 53; }
};

namespace access_private {
  // a static operator is a static member: its accessor has the class
  template struct access<overload<int>(&Static::operator()), Static>;
  template struct access<overload<int, int>(&Static::operator()), Static>;
  template struct access<overload<const std::string &>(&Static::operator()), Static>;

  template struct access<overload<int>(&Mixed::operator()), Mixed>;
  template struct access<overload<double>(&Mixed::operator())>;
  template struct access<overload<int, int>(&Mixed::operator())>;
}

void test_static_call_operator() {
  ASSERT(accessor<"()", Static>(1) == 41);
  ASSERT(accessor<"()", Static>(1, 2) == 42);
  ASSERT(accessor<"()", Static>("text") == 43);
  ASSERT(accessor<"()", Static>('a') == 41);
  static_assert(noexcept(accessor<"()", Static>(1, 2)));
  static_assert(!noexcept(accessor<"()", Static>(1)));

  Mixed m;
  ASSERT(accessor<"()", Mixed>(1) == 51);
  ASSERT(accessor<"()">(m, 1.5) == 52);
  ASSERT(accessor<"()">(m, 1, 2) == 53);
  printf("static operator(): tested\n");
}
#else
void test_static_call_operator() {}
#endif

#if CPP23 && defined(__cpp_multidimensional_subscript) && __cpp_multidimensional_subscript >= 202211L
class StaticGrid {
  static int operator[](int) { return 61; }
  static int operator[](int, int) { return 62; }
};

namespace access_private {
  template struct access<overload<int>(&StaticGrid::operator[]), StaticGrid>;
  template struct access<overload<int, int>(&StaticGrid::operator[]), StaticGrid>;
}

void test_static_subscript_operator() {
  ASSERT(accessor<"[]", StaticGrid>(1) == 61);
  ASSERT(accessor<"[]", StaticGrid>(1, 2) == 62);
  ASSERT(accessor<"[]", StaticGrid>('a', 2L) == 62);
  printf("static operator[]: tested\n");
}
#else
void test_static_subscript_operator() {}
#endif

int main() {
  test_overloaded_operators();
  test_variadic_operator();
  test_static_noexcept();
  test_subscript_with_more_parameters();
  test_static_call_operator();
  test_static_subscript_operator();
  printf("OK\n");
  return 0;
}
