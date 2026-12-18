// C++26 reflection: a member is registered by its reflection, template struct access<^^A::member>.
// A bit field and a reference member have no address, and reflection is the way of the language to them.
// gcc 16: -std=c++26 -freflection
#include "../include/access_private.hpp"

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

#if defined(__cpp_impl_reflection)

using access_private::accessor;

class Reflected {
  unsigned char m_bit : 1;
  unsigned char m_rest : 7;
  const unsigned m_const_bits : 3;
  int m_plain = 7;
  int &m_ref;
  const std::string &m_text;
  static inline int s_count = 9;

  int twice(int x) const noexcept { return 2 * x; }
  static int next(int x) { return x + 1; }

public:
  constexpr Reflected(const std::string &text)
      : m_bit{1}, m_rest{42}, m_const_bits{5}, m_ref{m_plain}, m_text{text} {}
  constexpr int rest() const { return m_rest; }
};

class Derived : Reflected {
public:
  using Reflected::Reflected;
};

namespace access_private {
  template struct access<^^Reflected::m_bit>;
  template struct access<^^Reflected::m_rest>;
  template struct access<^^Reflected::m_const_bits>;
  template struct access<^^Reflected::m_plain>;
  template struct access<^^Reflected::m_ref>;
  template struct access<^^Reflected::m_text>;
  // a static member needs no class next to it: the reflection knows it
  template struct access<^^Reflected::s_count>;
  template struct access<^^Reflected::twice>;
  template struct access<^^Reflected::next>;
}

// the macro is the reflection now, in the global namespace too
class Flags {
  unsigned m_a : 2 = 1;
  unsigned m_b : 3 = 6;
};
bit_field_accessor(Flags, m_a);
bit_field_accessor(Flags, m_b);

void test_bit_fields() {
  const std::string text = "text";
  Reflected r{text};
  const Reflected cr{text};

  unsigned char bit = accessor<"m_bit">(r);
  ASSERT(bit == 1);
  accessor<"m_bit">(r) = 0;
  ASSERT(accessor<"m_bit">(r) == 0);

  accessor<"m_rest">(r) = 255;
  ASSERT(r.rest() == 127);
  accessor<"m_rest">(&r) = 3;
  ASSERT(r.rest() == 3);

  // read only: const object, const bit field
  ASSERT(accessor<"m_rest">(cr) == 42);
  ASSERT(accessor<"m_const_bits">(r) == 5);
  static_assert(std::is_assignable_v<decltype(accessor<"m_rest">(r)), int>);
  static_assert(!std::is_assignable_v<decltype(accessor<"m_rest">(cr)), int>);
  static_assert(!std::is_assignable_v<decltype(accessor<"m_const_bits">(r)), int>);

  Flags f;
  ASSERT(accessor<"m_a">(f) == 1);
  accessor<"m_b">(f) = 2;
  ASSERT(accessor<"m_b">(f) == 2);
}

void test_reference_members() {
  const std::string text = "text";
  Reflected r{text};
  const Reflected cr{text};

  // the accessor is the reference itself
  static_assert(std::is_same_v<decltype(accessor<"m_ref">(r)), int &>);
  static_assert(std::is_same_v<decltype(accessor<"m_ref">(cr)), int &>);
  static_assert(std::is_same_v<decltype(accessor<"m_text">(r)), const std::string &>);

  ASSERT(&accessor<"m_ref">(r) == &accessor<"m_plain">(r));
  accessor<"m_ref">(r) = 11;
  ASSERT(accessor<"m_plain">(r) == 11);
  ASSERT(&accessor<"m_text">(r) == &text);
  ASSERT(accessor<"m_ref">(&r) == 11);
}

void test_members_with_an_address() {
  const std::string text = "text";
  Reflected r{text};

  ASSERT(accessor<"m_plain">(r) == 7);
  ASSERT(accessor<"s_count", Reflected>() == 9);
  ASSERT(accessor<"twice">(r, 21) == 42);
  static_assert(noexcept(accessor<"twice">(r, 21)));
  ASSERT(accessor<"next", Reflected>(1) == 2);
}

void test_behind_a_private_base() {
  const std::string text = "text";
  Derived d{text};

  accessor<"m_rest">(d) = 5;
  ASSERT(accessor<"m_rest">(d) == 5);
  accessor<"m_ref">(d) = 12;
  ASSERT(accessor<"m_plain">(d) == 12);
  ASSERT(accessor<"twice">(d, 'a') == 2 * 'a');
}

int main() {
  test_bit_fields();
  test_reference_members();
  test_members_with_an_address();
  test_behind_a_private_base();
  printf("OK\n");
  return 0;
}

#else

int main() {
  printf("this compiler has no C++26 reflection in this mode: nothing to test\n");
  return 0;
}

#endif
