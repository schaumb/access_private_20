// The name of a member comes from the way the compiler prints it, and every compiler prints in its own way.
// Every compiler has to find the same name for every kind of member.
#include "../include/access_private.hpp"
#include "../include/overload.hpp"

#include <compare>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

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

namespace ns {
template<class T, class U = int>
struct tmpl {};

inline int twice(int x) { return 2 * x; }

class N {
  int data = 0;
  const int cdata = 0;
  static int sdata;
  int arr[3] = {};
  int* ptr = nullptr;
  int (*fptr)(int) = nullptr;
  tmpl<int, tmpl<char>> tdata;
  // names that end like a keyword
  int t = 0, e = 0, count = 0, value = 0, not_const = 0, is_volatile = 0, noexcept_ = 0, operator_ = 0;

  int fn() { return 0; }
  int cfn() const { return 0; }
  int vfn() volatile { return 0; }
  int cvfn() const volatile { return 0; }
  int lfn() & { return 1; }
  int rfn() && { return 2; }
  int clfn() const & { return 3; }
  int crfn() const && { return 4; }
  int vlfn() volatile & { return 0; }
  int nfn() noexcept { return 0; }
  int cnfn() const noexcept { return 0; }
  int lnfn() & noexcept { return 5; }
  int crnfn() const && noexcept { return 6; }
  int cvrnfn() const volatile && noexcept { return 0; }
  int va(int, ...) { return 0; }
  int cva(int, ...) const { return 0; }
  int nva(int, ...) noexcept { return 0; }
  int lva(int, ...) & { return 0; }
  template<class T> T tfn(T v) { return v; }
  template<class T> T ctfn(T v) const noexcept { return v; }
  static int sfn() { return 0; }
  static int snfn() noexcept { return 0; }
  static int sva(int, ...) { return 0; }
  template<class T> static T stfn(T v) { return v; }

  std::vector<int> ret_template() { return {}; }
  std::map<int, std::pair<int, int>> ret_nested() const { return {}; }
  tmpl<int>& ret_ref() & { static tmpl<int> res; return res; }
  const tmpl<int>&& ret_rref() const && { static tmpl<int> res; return std::move(res); }
  int (*ret_fptr())(int) { return &twice; }
  int (N::*ret_mptr() const)(int) { return &N::tfn<int>; }
  void take_fptr(int (*)(int)) {}
  void take_template(std::vector<std::pair<int, int>>) const noexcept {}
  void take_refs(int&, const int&, int&&) & {}
  void take_ptrs(const char*, int*, N*) const & {}

  int operator+() const { return 0; }
  int operator+(int) const { return 0; }
  int operator-() & { return 0; }
  int operator*() const & { return 0; }
  N* operator&() && { return nullptr; }
  int operator&(int) const & noexcept { return 0; }
  bool operator&&(int) const { return false; }
  int operator()(int x) const { return 3 * x; }
  int operator()() & { return 7; }
  int operator[](int x) const { return 4 * x; }
  N* operator->() { return this; }
  int operator->*(int) const { return 0; }
  bool operator<(const N&) const { return false; }
  bool operator>(const N&) const { return false; }
  bool operator<=(const N&) const { return false; }
  bool operator>=(const N&) const { return false; }
  std::strong_ordering operator<=>(const N&) const { return std::strong_ordering::equal; }
  bool operator==(const N&) const { return false; }
  bool operator!=(const N&) const { return false; }
  int operator<<(int) const { return 0; }
  int operator>>(int) const { return 0; }
  int operator>>=(int) { return 0; }
  int operator<<=(int) & { return 0; }
  int operator,(int) const { return 0; }
  N& operator=(int) { return *this; }
  bool operator!() const { return false; }
  int operator~() const noexcept { return 0; }
  N& operator++() { return *this; }
  N operator++(int) { return {}; }
  int operator|(int) const && { return 0; }
  int operator^(int) volatile { return 0; }
  int operator%(int) const noexcept { return 0; }
  int operator/(int) & { return 0; }

public:
  N() = default;
};

int N::sdata = 0;
}
using ns::N;

namespace access_private {
  template<static_string Expected, auto P>
  struct named {
    static_assert(Expected == static_string{name_impl<decltype(P), P>()});
  };

  // data members
  template struct named<"data", &N::data>;
  template struct named<"cdata", &N::cdata>;
  template struct named<"sdata", &N::sdata>;
  template struct named<"arr", &N::arr>;
  template struct named<"ptr", &N::ptr>;
  template struct named<"fptr", &N::fptr>;
  template struct named<"tdata", &N::tdata>;
  template struct named<"t", &N::t>;
  template struct named<"e", &N::e>;
  template struct named<"count", &N::count>;
  template struct named<"value", &N::value>;
  template struct named<"not_const", &N::not_const>;
  template struct named<"is_volatile", &N::is_volatile>;
  template struct named<"noexcept_", &N::noexcept_>;
  template struct named<"operator_", &N::operator_>;

  // member functions: const, volatile, &, &&, noexcept, ellipsis in every place
  template struct named<"fn", &N::fn>;
  template struct named<"cfn", &N::cfn>;
  template struct named<"vfn", &N::vfn>;
  template struct named<"cvfn", &N::cvfn>;
  template struct named<"lfn", &N::lfn>;
  template struct named<"rfn", &N::rfn>;
  template struct named<"clfn", &N::clfn>;
  template struct named<"crfn", &N::crfn>;
  template struct named<"vlfn", &N::vlfn>;
  template struct named<"nfn", &N::nfn>;
  template struct named<"cnfn", &N::cnfn>;
  template struct named<"lnfn", &N::lnfn>;
  template struct named<"crnfn", &N::crnfn>;
  template struct named<"cvrnfn", &N::cvrnfn>;
  template struct named<"va", &N::va>;
  template struct named<"cva", &N::cva>;
  template struct named<"nva", &N::nva>;
  template struct named<"lva", &N::lva>;
  template struct named<"tfn", &N::tfn<int>>;
  template struct named<"tfn", (&N::tfn<ns::tmpl<int, char>>)>;
  template struct named<"ctfn", &N::ctfn<int>>;
#if HAS_STATIC_MEMBER_FUNCTION
  template struct named<"sfn", &N::sfn>;
  template struct named<"snfn", &N::snfn>;
  template struct named<"sva", &N::sva>;
  template struct named<"stfn", &N::stfn<int>>;
  template struct named<"stfn", (&N::stfn<ns::tmpl<int, char>>)>;
#endif

  // types with brackets around the name
  template struct named<"ret_template", &N::ret_template>;
  template struct named<"ret_nested", &N::ret_nested>;
  template struct named<"ret_ref", &N::ret_ref>;
  template struct named<"ret_rref", &N::ret_rref>;
  template struct named<"ret_fptr", &N::ret_fptr>;
  template struct named<"ret_mptr", &N::ret_mptr>;
  template struct named<"take_fptr", &N::take_fptr>;
  template struct named<"take_template", &N::take_template>;
  template struct named<"take_refs", &N::take_refs>;
  template struct named<"take_ptrs", &N::take_ptrs>;

  // operators: the name is the symbol
  template struct named<"+", static_cast<int (N::*)() const>(&N::operator+)>;
  template struct named<"+", static_cast<int (N::*)(int) const>(&N::operator+)>;
  template struct named<"-", (&N::operator-)>;
  template struct named<"*", &N::operator*>;
  template struct named<"&", static_cast<N* (N::*)() &&>(&N::operator&)>;
  template struct named<"&", static_cast<int (N::*)(int) const & noexcept>(&N::operator&)>;
  template struct named<"&&", &N::operator&&>;
  template struct named<"()", static_cast<int (N::*)(int) const>(&N::operator())>;
  template struct named<"()", static_cast<int (N::*)() &>(&N::operator())>;
  template struct named<"[]", &N::operator[]>;
  template struct named<"->", (&N::operator->)>;
  template struct named<"->*", (&N::operator->*)>;
  template struct named<"<", (&N::operator<)>;
  template struct named<">", (&N::operator>)>;
  template struct named<"<=", (&N::operator<=)>;
  template struct named<">=", (&N::operator>=)>;
  template struct named<"<=>", (&N::operator<=>)>;
  template struct named<"==", &N::operator==>;
  template struct named<"!=", &N::operator!=>;
  template struct named<"<<", (&N::operator<<)>;
  template struct named<">>", (&N::operator>>)>;
  template struct named<">>=", (&N::operator>>=)>;
  template struct named<"<<=", (&N::operator<<=)>;
  template struct named<",", (&N::operator,)>;
  template struct named<"=", static_cast<N& (N::*)(int)>(&N::operator=)>;
  template struct named<"!", &N::operator!>;
  template struct named<"~", &N::operator~>;
  template struct named<"++", static_cast<N& (N::*)()>(&N::operator++)>;
  template struct named<"++", static_cast<N (N::*)(int)>(&N::operator++)>;
  template struct named<"|", &N::operator|>;
  template struct named<"^", &N::operator^>;
  template struct named<"%", (&N::operator%)>;
  template struct named<"/", &N::operator/>;

  // and the accessors of some of them
  template struct access<&N::lfn>;
  template struct access<&N::rfn>;
  template struct access<&N::clfn>;
  template struct access<&N::crfn>;
  template struct access<&N::lnfn>;
  template struct access<&N::crnfn>;
  template struct access<&N::ret_fptr>;
  template struct access<static_cast<int (N::*)(int) const>(&N::operator())>;
  template struct access<static_cast<int (N::*)() &>(&N::operator())>;
  template struct access<&N::operator[]>;
  template struct access<(&N::operator->)>;
#if HAS_STATIC_MEMBER_FUNCTION
  template struct access<&N::stfn<int>, N>;
  template struct access<(&N::stfn<std::string>), N>;
#endif
}

class Child : N {};

template<class T>
concept has_lfn = requires { access_private::accessor<"lfn">(std::declval<T>()); };
template<class T>
concept has_rfn = requires { access_private::accessor<"rfn">(std::declval<T>()); };

int main() {
  using access_private::accessor;

  N n;
  const N cn;

  // &, && after the parameter list
  ASSERT(accessor<"lfn">(n) == 1);
  ASSERT(accessor<"rfn">(N{}) == 2);
  ASSERT(accessor<"clfn">(cn) == 3);
  ASSERT(accessor<"clfn">(n) == 3);
  ASSERT(accessor<"crfn">(std::move(cn)) == 4);
  ASSERT(accessor<"lnfn">(n) == 5);
  ASSERT(accessor<"crnfn">(N{}) == 6);
  static_assert(noexcept(accessor<"lnfn">(n)));
  static_assert(!noexcept(accessor<"lfn">(n)));

  // the function of an lvalue is not there for an rvalue, and the other way round
  static_assert(has_lfn<N&> && !has_lfn<N>);
  static_assert(has_rfn<N> && !has_rfn<N&>);

  // behind a private base class too
  Child child;
  ASSERT(accessor<"lfn">(child) == 1);
  ASSERT(accessor<"rfn">(Child{}) == 2);

  // operators by their symbol
  ASSERT(accessor<"()">(n, 5) == 15);
  ASSERT(accessor<"()">(n) == 7);
  ASSERT(accessor<"[]">(n, 5) == 20);
  ASSERT(accessor<"->">(n) == &n);

  // a function that returns a function pointer
  ASSERT(accessor<"ret_fptr">(n)(21) == 42);

#if HAS_STATIC_MEMBER_FUNCTION
  // static member function template
  ASSERT(accessor<"stfn", N>(4) == 4);
  ASSERT(accessor<"stfn", N>(std::string{"text"}) == "text");
#endif

  printf("OK\n");
  return 0;
}
