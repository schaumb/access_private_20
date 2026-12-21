# Introduction

This library is a collection of template hacks to access private members.
Why would you need this?
Testing.
There are some cases when we want to test a class, but we can't or don't want to modify it.
The reasons behind that might be the following:
  * It is part of a third-party software package and
    * Our build system would overwrite the changes we made
    * We don't want to maintain our version
  * Touching the internals would require a tremendous amount of recompilation of client codes, which might not be desired.

Why not use `#define private public`?
Because that's undefined behavior.
The C++ standard states that the relative order of members in a class with different access specifiers is undefined.

# Usage
```c++
class A {
  int m_i = 3;
  int m_f(int p) { return 14 * p; }
};

template struct access_private::access<&A::m_i>;

void foo() {
  A a;
  auto &i = access_private::accessor<"m_i">(a);
  assert(i == 3);
}

template struct access_private::access<&A::m_f>;

void bar() {
  A a;
  auto res = access_private::accessor<"m_f">(a, 3);
  assert(res == 42);
}
```

- You can call private member and static private functions, overloaded functions without macro keeping noexcept signature.
- You can also access static private variables without macro.
- You can invoke private operators, conversion operators and variadic functions without macro.
- You can invoke private constructors and the destructor.
- You can invoke private member functions with the default arguments.
- You can get private derived class addresses.
- You can get lambda's captured variables.
- You can read and write private bit fields.

For DETAILED USAGE and EXAMPLES, please take a look at [test.cpp](https://github.com/schaumb/access_private/blob/master/test/test.cpp), [new_tests.cpp](https://github.com/schaumb/access_private/blob/master/test/new_tests.cpp), [issue_tests.cpp](test/issue_tests.cpp), [name_tests.cpp](test/name_tests.cpp) and [operator_tests.cpp](test/operator_tests.cpp)!

## Operators
The name of an operator is its symbol, on every compiler: `accessor<"+">(a, b)`, `accessor<"()">(f, 1)`, `accessor<"[]">(a, 0)`, `accessor<"->">(p)`.
An overloaded operator is picked by the arguments, like any overloaded function.
The operators of C++23 work too: `operator[]` with more parameters is `accessor<"[]">(grid, 1, 2)`, and a static `operator()` or `operator[]` is a static member, so its accessor has the class: `accessor<"()", Class>(1)`.

## The call is like the real one
The arguments do not have to be the exact types of the parameters, and the object does not have to be the class that has the member.
`accessor<"name">(object, arguments...)` finds what `object.name(arguments...)` would find:
```c++
class Base {
  int m_i = 3;
  int m_f(long p) const { return 14 * p; }
  int m_f(const std::string& s) const { return s.empty() ? 0 : 1; }
};
class Derived : Base {}; // private base class

template struct access_private::access<&Base::m_i>;
template struct access_private::access<access_private::overload<long>(&Base::m_f)>;
template struct access_private::access<access_private::overload<const std::string&>(&Base::m_f)>;

void baz() {
  Derived d;
  access_private::accessor<"m_i">(d) = 4;           // the member of the private base class
  access_private::accessor<"m_f">(d, 3);            // int to long, object is not const
  access_private::accessor<"m_f">(d, "text");       // a temporary std::string
}
```
The name is looked for in the class of the object first, and in its base classes after that, so a member of a derived class hides the member of the base class.
The object and the parameters of the function can be written out to pick an overload by hand: `accessor<"m_f", Base&, long>(base, 3)`.

## Variadic functions
A function with an ellipsis is an overload like any other. For the same arguments the function without the ellipsis is called.
`vararg` after the name picks the variadic one by hand. Nothing else is needed, but the object and the parameters may follow it the same way as without it (`accessor<"f", vararg, V&, int>`, and `accessor<"s", vararg, Class>` for a static function):
```c++
class V {
  int f(int) { return 1; }
  int f(int, ...) { return 2; }
};

template struct access_private::access<static_cast<int (V::*)(int)>(&V::f)>;
template struct access_private::access<static_cast<int (V::*)(int, ...)>(&V::f)>;
// shorter on Clang and MSVC: overload<int>(&V::f) and vararg_overload<int>(&V::f)

void qux() {
  V v;
  access_private::accessor<"f">(v, 1);         // f(int)
  access_private::accessor<"f">(v, 1, 2, 3);   // f(int, ...)
  access_private::accessor<"f", access_private::vararg>(v, 1);   // f(int, ...)
}
```

## Conversion operators
A conversion operator is called by its type. There is no need for a name, which a template or a reference type would not have:
```c++
class W {
  operator std::vector<int>() const;
  operator int&();
};

template struct access_private::access<&W::operator std::vector<int>>;
template struct access_private::access<&W::operator int&>;

void quux() {
  W w;
  std::vector<int> v = access_private::conversion_accessor<std::vector<int>>(w);
  int& i = access_private::conversion_accessor<int&>(w);
}
```
When the type is an identifier, its name is an accessor too: `accessor<"A">(object)` calls `operator A`.

## Bit fields
There is no pointer to a bit field, so it needs a macro. The accessor returns an object that behaves like a reference to the bit field:
```c++
class F {
  unsigned char m_i : 1;
};

bit_field_accessor(F, m_i);

void corge() {
  F f;
  access_private::accessor<"m_i">(f) = 1;
  unsigned char i = access_private::accessor<"m_i">(f);
}
```

## C++23
The new kinds of member functions are members like any other:
* a static `operator()` or `operator[]`, and `operator[]` with more parameters (see Operators)
* a member function with an explicit object parameter: `template struct access_private::access<&A::f>;` for `int f(this const A& self)`. The object can be taken by value too (`this A self`).

## C++26 reflection
When the compiler has reflection (GCC 16: `-std=c++26 -freflection`), a member can be given by its reflection in place of its address:
```c++
class R {
  unsigned char m_i : 1;
  int& m_ref;
  static int s_count;
};

template struct access_private::access<^^R::m_i>;      // bit field
template struct access_private::access<^^R::m_ref>;    // reference member
template struct access_private::access<^^R::s_count>;  // static member: the reflection knows the class

void grault(R& r) {
  access_private::accessor<"m_i">(r) = 1;
  int& ref = access_private::accessor<"m_ref">(r);
  int& count = access_private::accessor<"s_count", R>();
}
```
A bit field and a reference member have no address, so there is no pointer to member to them. Reflection is the way of the language to reach them: it needs neither a macro nor a compiler that does not check the access, so it does not depend on the compiler. `bit_field_accessor` uses it when it is there.
Only GCC 16 has reflection now, so this is tested there only. See [reflection_tests.cpp](test/reflection_tests.cpp).

## Macros
`constructor`, `constructing_at`, `destructing_at`, `call_member_function_with`, `call_static_function_with`, `private_base`, `lambda_member_accessor` and `bit_field_accessor` can be used in the global namespace and in the `access_private` namespace.
They cannot be used in any other namespace: they are explicit instantiations, and the language allows those only in a namespace that encloses the template.

# How does it work?
The ISO C++ standard specifies that there is no access check in case of explicit
template instantiations (C++14 / 14.7.2 para 12).
We can exploit this by defining a static pointer to a member (or a friend function), which holds (returns) the address of the private member.
References:
* https://gist.github.com/dabrahams/1528856
* Advanced C++ FAQs: Volumes 1 & 2, pp 289 - 296

# Limitations

* We cannot access private reference members without C++26 reflection. (See this [issue](https://github.com/martong/access_private/issues/12).) On clang [this](https://tinyurl.com/clangexplicittemplate) could be solved.
* On MSVC, we cannot call private constructors/destructors, we cannot access the default arguments of the private functions, and we cannot access private bit fields. (See this [issue](https://tinyurl.com/msvcconstructor).) The bit fields need C++26 reflection there, which MSVC does not have yet.
* On Clang, the address of a member function with an explicit object parameter (C++23) cannot be a template argument: Clang says "must explicitly qualify name of member function when taking its address" for any use of it. `call_member_function_with` works for such a function.
* On GCC, `overload` and `vararg_overload` cannot pick between `f(int)` and `f(int, ...)`: the ellipsis is lost when GCC deduces from the overloaded name. Write the type out instead: `static_cast<int (V::*)(int, ...)>(&V::f)`.
* On Clang, we cannot get lambda's captured variables, because of the implementation: the captured variables are unnamed implicit members. Reflection does not see the captured variables either.
* We have a link-time error in case of only in-class declared `const static` variables if used as reference/pointer (or in debug build). That's because we'd take the address of that, and if that is not defined (i.e. the compiler does a compile-time insert of the const value), we'd have an undefined symbol. This can be workarounded with macro.
* An accessor sees what is registered before its first use. An `access` that comes after a call does not change what the same call finds later in the translation unit.

The private base class address is not a limitation anymore: it is a constant expression on every compiler.
It is made by a C-style cast, the one cast that the language allows to convert to an inaccessible base class.
That is the base class conversion without the access check, not a `reinterpret_cast`: it moves the pointer to the base class part of the object, also when the base class is not the first one or it is a virtual one.

# Compilers
I have done tests for the following compilers:
* LLVM
  * 21.1
  * 19.1 as the compiler of Visual Studio (clang with the MSVC standard library)
* GCC
  * 16.2
  * 15.2
  * 13.2
* MSVC 19.44 (Visual Studio 2022 17.14)

Test code is compiled with -std=c++20, and with -std=c++23 too (MSVC: /std:c++latest).
The reflection is tested with GCC 16.2, -std=c++26 -freflection.

# Notes
There is a [C++ standard *issue*](https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_active.html#2118) that says: 
> Stateful metaprogramming via friend injection techniques should be ill-formed

The library has one registry, and it is made this way. `::access_private::overload_slot<...>` declares a friend function `overload_at()`, which an `access<...>` defines later: that puts what the `access` gives access to at the end of the list of its name. An accessor reads the list, and the compiler does the overload resolution on it.
I am not sure, however, if that issue has been ever fixed.
