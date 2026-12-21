#ifndef ACCESS_PRIVATE_20_LIBRARY_H
#define ACCESS_PRIVATE_20_LIBRARY_H

#include <string_view>
#include <array>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

// C++26 reflection, when the compiler has it (gcc 16: -std=c++26 -freflection)
#if defined(__cpp_impl_reflection)
#include <meta>
#endif

namespace access_private {
  template<class Ptr, class Res, bool Noexcept = true, bool Vararg = false, class ...Args>
  struct freeptr {
    using res_type = Res;
    constexpr static bool is_noexcept = Noexcept;
    constexpr static bool has_vararg = Vararg;
    constexpr static auto args = sizeof...(Args);

    constexpr freeptr(Ptr ptr) : ptr{ptr} {}

    constexpr freeptr operator+() const { return *this; }

    Ptr ptr;
  };

  template<class Ptr, class Res, class Class, bool Noexcept = true, bool Vararg = false, class ...Args>
  struct memptr {
    using res_type = Res;
    using class_type = Class;
    constexpr static bool is_noexcept = Noexcept;
    constexpr static bool has_vararg = Vararg;
    constexpr static auto args = sizeof...(Args);

    constexpr memptr(Ptr ptr) : ptr{ptr} {}

    constexpr memptr operator+() const { return *this; }

    Ptr ptr;
  };

  template<class Res, class ...Args>
  freeptr(Res (* t)(Args...)) -> freeptr<decltype(t), Res, false, false, Args...>;
  template<class Res, class ...Args>
  freeptr(Res (* t)(Args...) noexcept) -> freeptr<decltype(t), Res, true, false, Args...>;
  template<class Res, class ...Args>
  freeptr(Res (* t)(Args..., ...)) -> freeptr<decltype(t), Res, false, true, Args...>;
  template<class Res, class ...Args>
  freeptr(Res (* t)(Args..., ...) noexcept) -> freeptr<decltype(t), Res, true, true, Args...>;

  template<class Res>
    requires(!std::is_function_v<Res>)
  freeptr(Res *) -> freeptr<Res *, Res>;

#define MEM_PTR_FROM_FREEPTR_NOE_VAR(MOD) \
  template<class Res, class M, class ...Ts> \
    requires(std::is_class_v<M>) \
  memptr(Res (* t)(M MOD, Ts...)) -> memptr<decltype(t), Res, M MOD, false, false, Ts...>; \
  template<class Res, class M, class ...Ts> \
    requires(std::is_class_v<M>) \
  memptr(Res (* t)(M MOD, Ts...) noexcept) -> memptr<decltype(t), Res, M MOD, true, false, Ts...>; \
  template<class Res, class M, class ...Ts> \
    requires(std::is_class_v<M>) \
  memptr(Res (* t)(M MOD, Ts..., ...)) -> memptr<decltype(t), Res, M MOD, false, true, Ts...>; \
  template<class Res, class M, class ...Ts> \
    requires(std::is_class_v<M>) \
  memptr(Res (* t)(M MOD, Ts..., ...) noexcept) -> memptr<decltype(t), Res, M MOD, true, true, Ts...>;

MEM_PTR_FROM_FREEPTR_NOE_VAR(*)
MEM_PTR_FROM_FREEPTR_NOE_VAR(&)
MEM_PTR_FROM_FREEPTR_NOE_VAR(&&)

#undef MEM_PTR_FROM_FREEPTR_NOE_VAR

  // C++23: an explicit object member function may take its object by value (this M self)
  template<class Res, class M, class ...Ts>
    requires(std::is_class_v<M>)
  memptr(Res (* t)(M, Ts...)) -> memptr<decltype(t), Res, M, false, false, Ts...>;
  template<class Res, class M, class ...Ts>
    requires(std::is_class_v<M>)
  memptr(Res (* t)(M, Ts...) noexcept) -> memptr<decltype(t), Res, M, true, false, Ts...>;
  template<class Res, class M, class ...Ts>
    requires(std::is_class_v<M>)
  memptr(Res (* t)(M, Ts..., ...)) -> memptr<decltype(t), Res, M, false, true, Ts...>;
  template<class Res, class M, class ...Ts>
    requires(std::is_class_v<M>)
  memptr(Res (* t)(M, Ts..., ...) noexcept) -> memptr<decltype(t), Res, M, true, true, Ts...>;

  template<class Res, class M>
    requires(!std::is_function_v<Res>)
  memptr(Res M::* t) -> memptr<decltype(t), Res, M>;

#define MEM_PTR_GETTER_NOE_VAR(CV_, REF_, REF_P_) \
  template<class Res, class M, class ...Ts> \
  memptr(Res (M::* t)(Ts...     ) CV_ REF_         ) -> memptr<decltype(t), Res, CV_ M REF_P_, false, false, Ts...>; \
  template<class Res, class M, class ...Ts> \
  memptr(Res (M::* t)(Ts...     ) CV_ REF_ noexcept) -> memptr<decltype(t), Res, CV_ M REF_P_, true , false, Ts...>; \
  template<class Res, class M, class ...Ts> \
  memptr(Res (M::* t)(Ts..., ...) CV_ REF_         ) -> memptr<decltype(t), Res, CV_ M REF_P_, false, true , Ts...>; \
  template<class Res, class M, class ...Ts> \
  memptr(Res (M::* t)(Ts..., ...) CV_ REF_ noexcept) -> memptr<decltype(t), Res, CV_ M REF_P_, true , true , Ts...>;

#define MEM_PTR_GETTER_CV(REF_, REF_P_) \
  MEM_PTR_GETTER_NOE_VAR(		       , REF_, REF_P_) \
  MEM_PTR_GETTER_NOE_VAR(const		   , REF_, REF_P_) \
  MEM_PTR_GETTER_NOE_VAR(volatile	   , REF_, REF_P_) \
  MEM_PTR_GETTER_NOE_VAR(const volatile, REF_, REF_P_)

MEM_PTR_GETTER_CV(  , *)
MEM_PTR_GETTER_CV( &, &)
MEM_PTR_GETTER_CV(&&,&&)

#undef MEM_PTR_GETTER_CV
#undef MEM_PTR_GETTER_NOE_VAR

  // Tag ties a name to a type: the same text with another Tag is another name. See conversion_key.
  template<std::size_t N, class Tag = void>
  struct static_string {
    consteval static_string(const char(&c)[N]) noexcept {
      for (auto *p = arr.data(); auto ch: c)
        *p++ = ch;
    }

    consteval static_string(std::array<char, N> c) noexcept {
      for (auto *p = arr.data(); auto ch: c)
        *p++ = ch;
    }

    consteval static_string(char prefix, std::array<char, N - 1> c) noexcept {
      auto *p = arr.data();
      *p++ = prefix;
      for (auto ch: c)
        *p++ = ch;
    }

    consteval static_string(std::string_view sv) {
      if (sv.size() != N-1)
        throw;
      for (auto *p = arr.data(); auto ch : sv)
        *p++ = ch;
      arr.back() = '\0';
    }

    constexpr bool operator==(const static_string&) const = default;
    template<std::size_t M, class Other>
      requires(N != M || !std::is_same_v<Tag, Other>)
    constexpr bool operator==(const static_string<M, Other>&) const {
      return false;
    }

    std::array<char, N> arr{};
  };

  template<std::size_t N>
  static_string(char prefix, std::array<char, N> c) -> static_string<N + 1>;

  // ix is at a bracket that closes: the index before the bracket that opens it
  constexpr std::size_t before_brackets(std::string_view sv, std::size_t ix, char open, char close) {
    for (std::size_t depth = 1; depth > 0;) {
      --ix;
      if (sv[ix] == close)
        ++depth;
      else if (sv[ix] == open)
        --depth;
    }
    return ix - 1;
  }

  // The symbols that end at ix are the name of an operator: they stand after the keyword.
  // If not, a > there closes the template arguments of a function template.
  constexpr bool ends_with_operator(std::string_view sv, std::size_t ix, std::string_view keyword) {
    const auto before = sv.find_last_not_of("+-*/%^&|~!=<>,()[]", ix);
    return before != std::string_view::npos && sv.substr(0, before + 1).ends_with(keyword);
  }

// clang has its own way to print names, also when it stands in for the Visual Studio compiler
#if defined(_MSC_VER) && !defined(__clang__)
  template <class T> struct wrap {
    static T not_exists;
  };

  template <class Base, class Member>
  static Base getBase(Member Base::*);

  // A current compiler prints the name of a data member. An older one printed its offset: for that
  // the name comes from the member of an object (wrap), which is not for the current one, as it
  // prints the same name for the members that are at the same offset of different classes.
  template<auto ptr>
  consteval bool prints_member_name() {
    constexpr std::string_view sv = __FUNCSIG__;
    const auto last = sv.rfind(">(void)");
    const auto first =
        sv.find_last_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789", last - 1);
    return first + 1 < last && !(sv[first + 1] >= '0' && sv[first + 1] <= '9');
  }
#endif

  template<class T, auto ptr>
  consteval auto name_impl() {
#if defined(_MSC_VER) && !defined(__clang__)
    if constexpr (std::is_member_object_pointer_v<decltype(ptr)> && !prints_member_name<ptr>()) {
      return name_impl<void,
                       &std::invoke(ptr,
                                    wrap<decltype(getBase(ptr))>::not_exists)>();
    } else {

      // A function is printed as a declaration: "int __cdecl X::name(int) const &". The name is
      // before the parameter list, and what is after the list is not part of it.
      constexpr std::string_view sv = __FUNCSIG__;
      constexpr auto last = [] (std::string_view text, std::size_t ix) {
        const auto word = [&] (std::string_view w) {
          const auto head = text.substr(0, ix + 1);
          return head.size() > w.size() && head.ends_with(w) &&
            (head[head.size() - w.size() - 1] == ' ' || head[head.size() - w.size() - 1] == ')');
        };
        while (true) {
          while (true) {
            if (text[ix] == ' ' || text[ix] == '&')
              --ix;
            else if (word("const"))
              ix -= 5;
            else if (word("volatile") || word("noexcept"))
              ix -= 8;
            else
              break;
          }
          if (text[ix] != ')')
            break;
          ix = before_brackets(text, ix, '(', ')');
          // A function that returns a function pointer is "int (__cdecl *__cdecl X::name(void))(int)":
          // that was the parameter list of the returned function, the one of the member is inside.
          if (text[ix] != ')' || ends_with_operator(text, ix, "::operator "))
            break;
          --ix;
        }
        if (text[ix] == '>' && !ends_with_operator(text, ix, "::operator "))
          ix = before_brackets(text, ix, '<', '>');
        return ix;
      } (sv, sv.find_last_not_of(" >(}", sv.size() - 6));
    constexpr std::string_view operator_suffix = "operator ";
#else
    constexpr std::string_view sv = __PRETTY_FUNCTION__;
    constexpr auto last = [] (std::string_view text, std::size_t ix) {
      // what closes the signature is cut, and with that the end of operator() and operator[] too
      if (((text[ix] == '(' && text[ix + 1] == ')') || (text[ix] == '[' && text[ix + 1] == ']')) &&
          text.substr(0, ix).ends_with("::operator"))
        return ix + 1;
      // gcc prints the template arguments of a static member function template
      if (text[ix] == '>' && !ends_with_operator(text, ix, "::operator"))
        return before_brackets(text, ix, '<', '>');
      return ix;
    } (sv, sv.find_last_not_of(" ])}"));
    constexpr std::string_view operator_suffix = "operator";
#endif
      constexpr auto firstx =
          sv.find_last_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789", last);
      constexpr auto firsty = last == firstx ?
          sv.find_last_not_of("+-*/%^&|~!=<>,()[]", last)
          : firstx;
      constexpr auto first =
          last != firstx ? firstx : firsty >= operator_suffix.size() &&
            sv.substr(firsty-operator_suffix.size()+1, operator_suffix.size()) == operator_suffix ?
                firsty : last;
      std::array<char, last - first + 1> res{};
      auto it = res.data();
      for (auto a = first + 1; a <= last; ++a)
        *it++ = sv[a];
      return res;

#if defined(_MSC_VER) && !defined(__clang__)
    }
#endif
  }

  // Is ptr a conversion function? Its name is a type, which a compiler may print in any shape
  // ("X::operator std::vector<int>", "X::operator vector", "X::__conv_op "), so the name itself is of no use.
  template<auto ptr>
  consteval bool names_conversion() {
#if defined(_MSC_VER) && !defined(__clang__)
    constexpr std::string_view sv = __FUNCSIG__;
#else
    constexpr std::string_view sv = __PRETTY_FUNCTION__;
#endif
    constexpr auto is_identifier = [] (char c) {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    };
    constexpr std::string_view prefix = "::operator ";
    constexpr std::string_view awaiter = "co_await";

    if (sv.find("::__conv_op") != std::string_view::npos)
      return true;
    const auto pos = sv.rfind(prefix);
    if (pos == std::string_view::npos)
      return false;
    // an operator symbol follows "operator " in visual studio, a type follows it everywhere
    const auto type = sv.substr(pos + prefix.size());
    if (type.starts_with(awaiter) && !is_identifier(type[awaiter.size()]))
      return false;
    return is_identifier(type.front()) || type.front() == ':';
  }

  template<typename T>
  consteval auto type_name() {
#if defined(_MSC_VER) && !defined(__clang__)
    constexpr std::string_view sv = __FUNCSIG__;
    constexpr auto last = sv.find_last_not_of(" >(", sv.size() - 6);
#else
    constexpr std::string_view sv = __PRETTY_FUNCTION__;
    constexpr auto last = sv.find_last_not_of(" ])}");
#endif
    constexpr auto first =
        sv.find_last_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789", last);
    std::array<char, last - first + 1> res{};
    auto it = res.data();
    for (auto a = first + 1; a <= last; ++a)
      *it++ = sv[a];
    return res;
  }

  template<static_string S, class ...Args>
  struct accessor_t;

  template<class ... Args>
  struct accessor_t<"", Args...> {
    constexpr static bool always_false = sizeof...(Args) != sizeof...(Args);
    static_assert(always_false, "Cannot able to recognize the type name. Please use the overloaded access");
  };

#if not defined(__clang__) and defined(__GNUC__)
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wnon-template-friend"
#   if __GNUC__ >= 16
// the registry has to ask whether a slot is taken before it takes it
#   pragma GCC diagnostic ignored "-Wsfinae-incomplete"
#   endif
#endif

  // The registry. An access<...> appends what it gives access to at the end of the list of its name.
  // A call reads the list of the name, and the compiler does the overload resolution on what is there.
  // Key is the accessor without arguments: accessor_t<S> for the members of an object, and
  // accessor_t<S, Class> for the static members of Class.
  template<class Key, std::size_t N>
  struct overload_slot {
    friend constexpr auto overload_at(overload_slot);
  };

  template<class Key, std::size_t N, class Entry>
  struct overload_fill {
    friend constexpr auto overload_at(overload_slot<Key, N>) { return static_cast<Entry *>(nullptr); }
  };

  // The number of the taken slots. An instantiation answers once, and the answer changes with every
  // registration: Unique is there to make each question a new instantiation.
  template<class Key, class Unique, std::size_t N = 0>
  consteval std::size_t overload_count() {
    if constexpr (requires { overload_at(overload_slot<Key, N>{}); })
      return overload_count<Key, Unique, N + 1>();
    else
      return N;
  }

  template<class Key, class Entry, std::size_t N = overload_count<Key, Entry>()>
  struct overload_register : overload_fill<Key, N, Entry> {
  };

  template<class ...Ts>
  struct overload_list {
  };

  template<class Key, class Indices>
  struct overload_collect;

  template<class Key, std::size_t ...Is>
  struct overload_collect<Key, std::index_sequence<Is...>> {
    using type = overload_list<std::remove_pointer_t<decltype(overload_at(overload_slot<Key, Is>{}))>...>;
  };

  // The list as it is where Unique is first used. One call site sees what was registered before it;
  // a later call with the same argument types sees the same list.
  template<class Key, class Unique>
  using overloads = typename overload_collect<Key, std::make_index_sequence<overload_count<Key, Unique>()>>::type;

  template<class ...Ts>
  struct lookup;

  // An entry of the registry. T is the pointer, or what converts to it; Type is what is known about
  // it (memptr or freeptr); Base is the class of a static member, and void for the member of an object.
  template<auto T, class Base, class Type>
  struct overload_entry;

  // the entry of a private type: see type_access
  template<class T>
  struct type_entry;

  // The first argument of an accessor after the name, to pick the C variadic function by hand:
  // accessor<"f", vararg> is f(int, ...) where there is f(int) too.
  // What follows it is the same as without it: accessor<"f", vararg, A &, int>, accessor<"f", vararg, Class>.
  struct vararg;

  // class of the object a member is asked from: First is cv C &, cv C or cv C *
  template<class First>
  using object_class = std::remove_cv_t<std::remove_pointer_t<std::remove_cvref_t<First>>>;

  template<class From, class To>
  using copy_cv = std::conditional_t<std::is_const_v<From>,
      std::conditional_t<std::is_volatile_v<From>, const volatile To, const To>,
      std::conditional_t<std::is_volatile_v<From>, volatile To, To>>;

  // the object First, seen as its base class Owner
  template<class First, class Owner>
  using object_as = std::conditional_t<std::is_pointer_v<std::remove_cvref_t<First>>,
      std::add_pointer_t<copy_cv<std::remove_pointer_t<std::remove_cvref_t<First>>, Owner>>,
      std::conditional_t<std::is_lvalue_reference_v<First>,
          std::add_lvalue_reference_t<copy_cv<std::remove_reference_t<First>, Owner>>,
          std::add_rvalue_reference_t<copy_cv<std::remove_reference_t<First>, Owner>>>>;

#if defined(__clang__) || defined(__GNUC__)
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wold-style-cast"
#endif

  // Of all the casts only the C-style one is allowed to reach an inaccessible base class.
  // To a base class it is the base class conversion without the access check: it moves the pointer
  // to the base class part of the object, and it is a constant expression. To any other class it
  // would be a reinterpret_cast, so both of its users take a base class only.
  template<class Owner, class First>
    requires(std::is_base_of_v<Owner, object_class<First>>)
  constexpr object_as<First, Owner> as_base(First &&object) noexcept {
    return (object_as<First, Owner>) std::forward<First>(object);
  }

  template<class Derived, class Base>
    requires(std::is_base_of_v<Base, Derived>)
  constexpr inline static auto cast_base_ = [] (Derived* p) noexcept -> Base* { return (Base*) p; };

#if defined(__clang__) || defined(__GNUC__)
#   pragma GCC diagnostic pop
#endif

  // what a call asks from an entry before it makes a function of it
  template<class Entry>
  struct entry_traits;

  template<auto T, class Base, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args>
  struct entry_traits<overload_entry<T, Base, memptr<Ptr, Res, Class, noexc, varg, Args...>>> {
    using owner = object_class<Class>;
    using parameters = overload_list<Args...>;
    constexpr static bool variadic = varg;
  };

  template<auto T, class Base, class Ptr, class Res, bool noexc, bool varg, class ...Args>
  struct entry_traits<overload_entry<T, Base, freeptr<Ptr, Res, noexc, varg, Args...>>> {
    using owner = Base;
    using parameters = overload_list<Args...>;
    constexpr static bool variadic = varg;
  };

  template<class T>
  struct entry_traits<type_entry<T>> {
    using owner = void;
    using parameters = overload_list<>;
    constexpr static bool variadic = false;
  };

  template<class Entry>
  using entry_owner = typename entry_traits<Entry>::owner;

  // Which entries take part in a call. Two things narrow them, and both have to fit.
  // The kind: every overload of the name, or the C variadic ones only for accessor<"name", vararg, ...>.
  struct all_overloads {
    template<class Entry>
    constexpr static bool fits = true;
  };

  struct variadic_overloads {
    template<class Entry>
    constexpr static bool fits = entry_traits<Entry>::variadic;
  };

  // The parameters: any, or exactly these when the accessor spells them out. A C variadic function
  // with these parameters fits too: it is there for a call that has more arguments.
  struct any_parameters {
    template<class Entry>
    constexpr static bool fits = true;
  };

  template<class ...Args>
  struct parameters {
    template<class Entry>
    constexpr static bool fits = std::is_same_v<typename entry_traits<Entry>::parameters, overload_list<Args...>>;
  };

  template<class ...Fs>
  struct overload_set : Fs... {
    using Fs::operator()...;
  };

  // an entry that takes no part: the using-declaration of overload_set still needs a name to find
  template<class Entry>
  struct no_candidate {
    void operator()(no_candidate) const = delete;
  };

  // The overload resolution of the compiler picks which registered member a call belongs to, and
  // nothing more: the candidates below are declarations only. What they pick is called with the
  // arguments of the caller, so the parameters of the member are made from those, as they are in a
  // call of the member itself. Nothing is copied on the way, and what the call throws, or does not,
  // is what the call of the member throws with these arguments.
  // address: what is registered takes a pointer to the object, and the caller has the object.
  // The pointer is a constant of its own: making it is not a part of the call, and of its noexcept.
  template<auto T, bool address>
  struct member_call;

  template<auto T>
  struct member_call<T, false> {
    constexpr static auto pointer = memptr{+T}.ptr;

    template<class Object, class ...Ts>
    constexpr static auto invoke(Object &&object, Ts &&... ts)
      noexcept(noexcept(std::invoke(pointer, std::forward<Object>(object), std::forward<Ts>(ts)...)))
      -> decltype(std::invoke(pointer, std::forward<Object>(object), std::forward<Ts>(ts)...))
    {
      return std::invoke(pointer, std::forward<Object>(object), std::forward<Ts>(ts)...);
    }
  };

  template<auto T>
  struct member_call<T, true> {
    constexpr static auto pointer = memptr{+T}.ptr;

    template<class Object, class ...Ts>
    constexpr static auto invoke(Object &&object, Ts &&... ts)
      noexcept(noexcept(std::invoke(pointer, std::addressof(object), std::forward<Ts>(ts)...)))
      -> decltype(std::invoke(pointer, std::addressof(object), std::forward<Ts>(ts)...))
    {
      return std::invoke(pointer, std::addressof(object), std::forward<Ts>(ts)...);
    }
  };

  // A registered member as a function declaration, for the overload resolution of the compiler.
  // Object is its object parameter, Args are the parameters the member is declared with.
  template<auto T, bool address, bool varg, class Object, class ...Args>
  struct member_candidate;

  template<auto T, bool address, class Object, class ...Args>
  struct member_candidate<T, address, false, Object, Args...> {
    member_call<T, address> operator()(Object, Args...) const;
  };

  // The C variadic one has a real ellipsis: the compiler ranks what goes to it the way it does for
  // f(int, ...), where any conversion to a parameter is better. It is a template too: when nothing
  // else tells the two apart, the compiler prefers f(int) to f(int, ...).
  template<auto T, bool address, class Object, class ...Args>
  struct member_candidate<T, address, true, Object, Args...> {
    template<int = 0>
    member_call<T, address> operator()(Object, Args..., ...) const;
  };

  // the functions an entry is for the overload resolution
  template<class Entry>
  struct member_candidates;

  // & or && after the member function, or a function that takes its object by reference
  template<auto T, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args>
    requires(std::is_reference_v<Class>)
  struct member_candidates<overload_entry<T, void, memptr<Ptr, Res, Class, noexc, varg, Args...>>> :
      member_candidate<T, false, varg, Class, Args...> {
  };

  // A member function without & or &&, or a function that takes a pointer to its object:
  // it is there for a pointer, an lvalue and an rvalue
  template<auto T, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args>
    requires(std::is_pointer_v<Class>)
  struct member_candidates<overload_entry<T, void, memptr<Ptr, Res, Class, noexc, varg, Args...>>> : overload_set<
      member_candidate<T, false, varg, Class, Args...>,
      member_candidate<T, !std::is_member_pointer_v<Ptr>, varg, std::remove_pointer_t<Class> &, Args...>,
      member_candidate<T, !std::is_member_pointer_v<Ptr>, varg, std::remove_pointer_t<Class> &&, Args...>> {
  };

  // C++23: an explicit object member function that takes its object by value (this Class self).
  // The object is copied or moved into it by the call, as any other argument that is taken by value.
  template<auto T, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args>
    requires(std::is_class_v<Class> && !std::is_member_object_pointer_v<Ptr>)
  struct member_candidates<overload_entry<T, void, memptr<Ptr, Res, Class, noexc, varg, Args...>>> :
      member_candidate<T, false, varg, Class, Args...> {
  };

  // A data member is there for its object, const or not, lvalue or rvalue, and for a pointer to it
  template<auto T, class Ptr, class Res, class Class>
    requires(std::is_class_v<Class> && std::is_member_object_pointer_v<Ptr>)
  struct member_candidates<overload_entry<T, void, memptr<Ptr, Res, Class, true, false>>> {
    template<class Object>
      requires(std::is_same_v<object_class<Object>, Class>)
    member_call<T, false> operator()(Object &&) const;
  };

  // Owner has the name, and hides it in every other base class of D that has it too
  template<class D, class Owner, class ...Entries>
  constexpr inline bool is_owner = std::is_base_of_v<Owner, D> &&
      ((!std::is_base_of_v<entry_owner<Entries>, D> || std::is_base_of_v<entry_owner<Entries>, Owner>) && ...);

  // The class where the compiler finds the name, looking from D: D itself, or a base class of it.
  // void if the name is not there, or it is in more than one base class.
  template<class D, class List, class ...Entries>
  struct overload_owner : std::type_identity<void> {
  };

  template<class D, class ...All, class Entry, class ...Entries>
  struct overload_owner<D, overload_list<All...>, Entry, Entries...> : std::conditional_t<
      is_owner<D, entry_owner<Entry>, All...>,
      std::type_identity<entry_owner<Entry>>,
      overload_owner<D, overload_list<All...>, Entries...>> {
  };

  // A member is looked up the way the compiler would do it. The name is found in the class of the
  // object, or in a base class of it, which may be a private one: the object is seen as that class.
  // The overloads of the name there are the candidates, so the arguments may need a conversion to
  // get to the parameters, and a const member function is there for an object that is not const.
  template<class List, class First, class Kind, class Parameters>
  struct member_overloads;

  template<class ...Entries, class First, class Kind, class Parameters>
  struct member_overloads<overload_list<Entries...>, First, Kind, Parameters> {
    using owner = typename overload_owner<object_class<First>, overload_list<Entries...>, Entries...>::type;
    using set = overload_set<std::conditional_t<
        std::is_same_v<owner, entry_owner<Entries>> &&
        Kind::template fits<Entries> && Parameters::template fits<Entries>,
        member_candidates<Entries>, no_candidate<Entries>>...>;

    // what the compiler picks for these arguments: a member_call
    template<class Object, class ...Ts>
    using pick = decltype(set{}(as_base<owner>(std::declval<Object>()), std::declval<Ts>()...));

    template<class Object, class ...Ts>
    constexpr auto operator()(Object &&object, Ts &&... ts) const
      noexcept(noexcept(
        pick<Object, Ts...>::invoke(as_base<owner>(std::forward<Object>(object)), std::forward<Ts>(ts)...)))
      -> decltype(pick<Object, Ts...>::invoke(as_base<owner>(std::forward<Object>(object)), std::forward<Ts>(ts)...))
    {
      return pick<Object, Ts...>::invoke(as_base<owner>(std::forward<Object>(object)), std::forward<Ts>(ts)...);
    }
  };

  // Accessor is the accessor without the vararg: that is in Kind
  template<class Kind, class Accessor, class ...Ts>
  struct member_lookup;

  // accessor<"name">(first, ts...)
  template<class Kind, static_string S, class First, class ...Ts>
  struct member_lookup<Kind, accessor_t<S>, First, Ts...> : member_overloads<
      overloads<accessor_t<S>, lookup<Kind, accessor_t<S>, First, Ts...>>, First, Kind, any_parameters> {
  };

  // accessor<"name", A, Args...>(a, ts...)
  template<class Kind, static_string S, class A, class ...Args, class ...Ts>
  struct member_lookup<Kind, accessor_t<S, A, Args...>, Ts...> : member_overloads<
      overloads<accessor_t<S>, lookup<Kind, accessor_t<S, A, Args...>, Ts...>>, A, Kind, parameters<Args...>> {
  };

  // The same for the static members: what the compiler picks, and how that is called
  template<auto T>
  struct static_call {
    constexpr static auto pointer = freeptr{+T}.ptr;

    template<class ...Ts>
    constexpr static auto invoke(Ts &&... ts)
      noexcept(noexcept(std::invoke(pointer, std::forward<Ts>(ts)...)))
      -> decltype(std::invoke(pointer, std::forward<Ts>(ts)...))
    {
      return std::invoke(pointer, std::forward<Ts>(ts)...);
    }
  };

  // a static variable: the accessor without an argument is the variable
  template<auto T>
  struct variable_call {
    constexpr static auto pointer = freeptr{+T}.ptr;

    constexpr static decltype(auto) invoke() noexcept {
      return *pointer;
    }
  };

  // a private type: there is nothing to call, the result is for a decltype (see type_accessor)
  template<class T>
  struct type_call {
    static T *invoke() noexcept;
  };

  // A registered static function as a function declaration, for the overload resolution of the compiler
  template<auto T, bool varg, class ...Args>
  struct static_candidate;

  template<auto T, class ...Args>
  struct static_candidate<T, false, Args...> {
    static_call<T> operator()(Args...) const;
  };

  // the C variadic one: see member_candidate
  template<auto T, class ...Args>
  struct static_candidate<T, true, Args...> {
    template<int = 0>
    static_call<T> operator()(Args..., ...) const;
  };

  template<class Entry>
  struct static_candidates;

  template<auto T, class Base, class Ptr, class Res, bool noexc, bool varg, class ...Args>
    requires(std::is_function_v<std::remove_pointer_t<Ptr>>)
  struct static_candidates<overload_entry<T, Base, freeptr<Ptr, Res, noexc, varg, Args...>>> :
      static_candidate<T, varg, Args...> {
  };

  template<auto T, class Base, class Ptr, class Res>
    requires(!std::is_function_v<std::remove_pointer_t<Ptr>>)
  struct static_candidates<overload_entry<T, Base, freeptr<Ptr, Res>>> {
    variable_call<T> operator()() const;
  };

  template<class T>
  struct static_candidates<type_entry<T>> {
    type_call<T> operator()() const;
  };

  template<class List, class Kind, class Parameters>
  struct static_overloads;

  template<class ...Entries, class Kind, class Parameters>
  struct static_overloads<overload_list<Entries...>, Kind, Parameters> {
    using set = overload_set<std::conditional_t<
        Kind::template fits<Entries> && Parameters::template fits<Entries>,
        static_candidates<Entries>, no_candidate<Entries>>...>;

    // what the compiler picks for these arguments: a static_call, a variable_call or a type_call
    template<class ...Ts>
    using pick = decltype(set{}(std::declval<Ts>()...));

    template<class ...Ts>
    constexpr auto operator()(Ts &&... ts) const
      noexcept(noexcept(pick<Ts...>::invoke(std::forward<Ts>(ts)...)))
      -> decltype(pick<Ts...>::invoke(std::forward<Ts>(ts)...))
    {
      return pick<Ts...>::invoke(std::forward<Ts>(ts)...);
    }
  };

  template<class Kind, class Accessor, class ...Ts>
  struct static_lookup;

  // accessor<"name", Class>(ts...)
  template<class Kind, static_string S, class Base, class ...Ts>
  struct static_lookup<Kind, accessor_t<S, Base>, Ts...> : static_overloads<
      overloads<accessor_t<S, Base>, lookup<Kind, accessor_t<S, Base>, Ts...>>, Kind, any_parameters> {
  };

  // accessor<"name", Class, Arg, Args...>(ts...)
  template<class Kind, static_string S, class Base, class Arg, class ...Args, class ...Ts>
  struct static_lookup<Kind, accessor_t<S, Base, Arg, Args...>, Ts...> : static_overloads<
      overloads<accessor_t<S, Base>, lookup<Kind, accessor_t<S, Base, Arg, Args...>, Ts...>>,
      Kind, parameters<Arg, Args...>> {
  };

  // The three shapes of an accessor. Each of them is there twice: for every overload of the name,
  // and with vararg after the name for the C variadic ones only.

  // accessor<"name">(object, arguments...): a member of the object
  template<class Kind, static_string S>
  struct member_accessor {
    template<class First, class ...Ts>
      requires requires {
        member_lookup<Kind, accessor_t<S>, First, Ts...>{}(std::declval<First>(), std::declval<Ts>()...);
      }
    constexpr decltype(auto) operator()(First &&f, Ts &&... ts) const
      noexcept(noexcept(
        member_lookup<Kind, accessor_t<S>, First, Ts...>{}(std::declval<First>(), std::declval<Ts>()...)))
    {
      return member_lookup<Kind, accessor_t<S>, First, Ts...>{}(std::forward<First>(f), std::forward<Ts>(ts)...);
    }
  };

  // accessor<"name", A &, Args...>(object, arguments...): the object and the parameters of the member
  // are spelled out, to pick an overload by hand. A is a reference or a pointer to the object.
  template<class Kind, static_string S, class A, class ...Args>
  struct spelled_member_accessor {
    template<class ...Ts>
      requires requires {
        member_lookup<Kind, accessor_t<S, A, Args...>, Ts...>{}(std::declval<A>(), std::declval<Ts>()...);
      }
    constexpr decltype(auto) operator()(A f, Ts &&... ts) const
      noexcept(noexcept(
        member_lookup<Kind, accessor_t<S, A, Args...>, Ts...>{}(std::declval<A>(), std::declval<Ts>()...)))
    {
      return member_lookup<Kind, accessor_t<S, A, Args...>, Ts...>{}(std::forward<A>(f), std::forward<Ts>(ts)...);
    }
  };

  // accessor<"name", Class>(arguments...): a static member of Class.
  // accessor<"name", Class, Args...>(arguments...): with the parameters of the function spelled out.
  template<class Kind, static_string S, class Base, class ...Args>
  struct static_accessor {
    template<class ...Ts>
      requires requires { static_lookup<Kind, accessor_t<S, Base, Args...>, Ts...>{}(std::declval<Ts>()...); }
    constexpr decltype(auto) operator()(Ts &&... ts) const
      noexcept(noexcept(static_lookup<Kind, accessor_t<S, Base, Args...>, Ts...>{}(std::declval<Ts>()...)))
    {
      return static_lookup<Kind, accessor_t<S, Base, Args...>, Ts...>{}(std::forward<Ts>(ts)...);
    }
  };

  template<static_string S>
    requires(S != static_string{""})
  struct accessor_t<S> : member_accessor<all_overloads, S> {
    friend constexpr auto contain_type(accessor_t);
    friend constexpr auto member_type(accessor_t);
  };

  template<static_string S, class A, class ...Args>
    requires(S != static_string{""} && (std::is_reference_v<A> || std::is_pointer_v<A>))
  struct accessor_t<S, A, Args...> : spelled_member_accessor<all_overloads, S, A, Args...> {
  };

  template<static_string S, class Base, class ...Args>
    requires(S != static_string{""} && std::is_class_v<Base> && !std::is_same_v<Base, vararg>)
  struct accessor_t<S, Base, Args...> : static_accessor<all_overloads, S, Base, Args...> {
  };

  // accessor<"name", vararg>, accessor<"name", vararg, A &, Args...>, accessor<"name", vararg, Class, Args...>
  template<static_string S>
    requires(S != static_string{""})
  struct accessor_t<S, vararg> : member_accessor<variadic_overloads, S> {
  };

  template<static_string S, class A, class ...Args>
    requires(S != static_string{""} && (std::is_reference_v<A> || std::is_pointer_v<A>))
  struct accessor_t<S, vararg, A, Args...> : spelled_member_accessor<variadic_overloads, S, A, Args...> {
  };

  template<static_string S, class Base, class ...Args>
    requires(S != static_string{""} && std::is_class_v<Base>)
  struct accessor_t<S, vararg, Base, Args...> : static_accessor<variadic_overloads, S, Base, Args...> {
  };

#if not defined(__clang__) and defined(__GNUC__)
#   pragma GCC diagnostic pop
#endif


  // access_impl puts an entry in the registry: under the name for the member of an object, under
  // the name and the class for a static member. str is the name.
  template<auto T, class = void, class Type = decltype(T),
            auto str = name_impl<decltype(T.ptr), T.ptr>()
            >
  struct access_impl;

  template<auto T, class Type, auto str>
  struct access_impl<T, void, Type, str> :
      overload_register<accessor_t<str>, overload_entry<T, void, Type>> {
    static_assert(static_string{str} != static_string{""},
      "Cannot able to recognize the name. Please use the overloaded access");
  };

  template<auto T, class Base, class Type, auto str>
    requires(!std::is_void_v<Base>)
  struct access_impl<T, Base, Type, str> :
      overload_register<accessor_t<str, Base>, overload_entry<T, Base, Type>> {
    static_assert(static_string{str} != static_string{""},
      "Cannot able to recognize the name. Please use the overloaded access");
  };

  template<auto T, class = void, static_string = "">
  struct access;

  template<auto T, class Res = typename decltype(memptr{T})::res_type,
    static_string N = name_impl<decltype(T), T>()>
  concept is_operator = std::string_view{N.data}.find_first_not_of("+-*/%^&|~!=<>,()[]") == std::string_view::npos;

  template<auto T, class Res = typename decltype(memptr{T})::res_type>
  concept is_conversion_op =
    decltype(memptr{T})::args == 0 && !decltype(memptr{T})::has_vararg &&
    !std::is_void_v<Res> && names_conversion<T>();

  // member / function
  template<auto T>
    requires(requires { memptr{T}; } && !is_conversion_op<T> && !is_operator<T>)
  struct access<T> : access_impl<memptr{T}> {
  };

  // Member of a base class of M. The base class may be a private one.
  // accessor<"name">(m) finds the member without this too: it is here to say that the member is meant for M.
  template<auto T, class M>
    requires(requires { memptr{T}; } && !requires{ freeptr{T}; } && !is_conversion_op<T> && !is_operator<T> &&
    !std::is_void_v<M> &&
    !std::is_same_v<typename decltype(memptr{T})::class_type, M> &&
    std::is_base_of_v<typename decltype(memptr{T})::class_type, M>
    )
  struct access<T, M> : access<T> {
  };

  // operator
  template<auto T> requires(is_operator<T>)
  struct access<T> : access_impl<memptr{T}> {
  };

  // The name of a conversion operator is a type. A type has no spelling that is the same everywhere
  // (a template, an alias, a reference), so the accessor of a conversion is named by the type itself:
  // the Tag of the name.
  template<class To>
  struct conversion_to;

  template<class To>
  constexpr inline static_string<9, conversion_to<To>> conversion_key{"operator"};

  template<auto T>
  struct conversion_access : access_impl<memptr{T}, void, decltype(memptr{T}),
      conversion_key<typename decltype(memptr{T})::res_type>> {
  };

  struct no_access {
  };

  // conversion operator: by its type, and by the name of the type too, if that is an identifier
  template<auto T> requires(is_conversion_op<T>)
  struct access<T> : conversion_access<T>, std::conditional_t<
      (type_name<typename decltype(memptr{T})::res_type>().size() > 1),
      access_impl<memptr{T}, void, decltype(memptr{T}), type_name<typename decltype(memptr{T})::res_type>()>,
      no_access> {};

  // conversion operator with unique name
  template<auto T, static_string str> requires(requires { memptr{T}; } &&
    is_conversion_op<T>)
  struct access<T, void, str> : conversion_access<T>,
      access_impl<memptr{T}, void, decltype(memptr{T}), str> {};

  // static member/function
  template<auto T, class V> requires(std::same_as<decltype(T), decltype(+T)> && requires { freeptr{T}; } &&
             !std::is_void_v<V>)
  struct access<T, V> : access_impl<freeptr{T}, V> {
  };

  // constructor
  template<auto T, class V> requires(!std::same_as<decltype(T), decltype(+T)> &&
             !std::is_void_v<V> &&
             std::same_as<V, typename decltype(freeptr{+T})::res_type>)
  struct access<T, V> : access_impl<T, V, decltype(freeptr{+T}),
                                    static_string{"construct"}
                                    > {
  };

  // destruct_at
  template<auto T, class V> requires(!std::same_as<decltype(T), decltype(+T)> && !std::is_void_v<V> &&
             std::is_void_v<typename decltype(freeptr{+T})::res_type>)
  struct access<T, V> : access_impl<T, V, decltype(freeptr{+T}),
                                    static_string{'~', type_name<V>()}
                                    > {
  };

  // destruct_at with unique name
  template<auto T, class V, static_string str> requires(!std::same_as<decltype(T), decltype(+T)> && !std::is_void_v<V> &&
             std::is_void_v<typename decltype(freeptr{+T})::res_type>)
  struct access<T, V, str> : access_impl<T, V, decltype(freeptr{+T}),
                                    static_string{'~', str.arr}
  > {};

  // construct_at
  template<auto T, class V> requires(!std::same_as<decltype(T), decltype(+T)> && !std::is_void_v<V> &&
             std::same_as<V &, typename decltype(freeptr{+T})::res_type>)
  struct access<T, V> : access_impl<T, V, decltype(freeptr{+T}),
                                    type_name<V>()
                                    > {};

  // construct_at with unique name
  template<auto T, class V, static_string str> requires(!std::same_as<decltype(T), decltype(+T)> && !std::is_void_v<V> &&
             std::same_as<V &, typename decltype(freeptr{+T})::res_type>)
  struct access<T, V, str> : access_impl<T, V, decltype(freeptr{+T}), str
                                    > {};

  // base class conversion
  template<auto T> requires(!std::same_as<decltype(T), decltype(+T)> &&
             std::is_pointer_v<typename decltype(freeptr{+T})::res_type> && requires { memptr{+T}; })
  struct access<T, void> : access_impl<T, void, decltype(memptr{+T}),
                                   type_name<std::remove_pointer_t<typename decltype(freeptr{+T})::res_type>>()
                                    > {
  };

  // base class conversion with unique name
  template<auto T, static_string str> requires(!std::same_as<decltype(T), decltype(+T)> &&
             std::is_pointer_v<typename decltype(freeptr{+T})::res_type> && requires { memptr{+T}; })
  struct access<T, void, str> : access_impl<T, void, decltype(memptr{+T}), str> {};

  // default or specific arguments
  template<auto T, static_string S, class V = void>
  struct unique_access;
  template<auto T, static_string S>
    requires(std::is_member_object_pointer_v<decltype(T)>)
  struct unique_access<T, S, void> : access_impl<memptr{T}, void,
                                                 decltype(memptr{T}), S
                                                 > {
  };

  template<auto T, static_string S>
    requires(!std::same_as<decltype(T), decltype(+T)> && requires { memptr{+T}; })
  struct unique_access<T, S, void> : access_impl<T, void,
                                                 decltype(memptr{+T}), S
                                                 > {
  };

  template<auto T, static_string S, class V>
    requires(!std::same_as<decltype(T), decltype(+T)> && !std::is_void_v<V>)
  struct unique_access<T, S, V> : access_impl<T, V, decltype(freeptr{+T}), S
                                              > {
  };


  template<static_string S, class ...Args>
  constexpr static accessor_t<S, Args...> accessor{};

  // conversion_accessor<To>(object) calls the private operator To of the object
  template<class To, class ...Args>
  constexpr static accessor_t<conversion_key<To>, Args...> conversion_accessor{};

  // A bit field has no address, so there is no pointer to member to it. It is read and written by a
  // pair of functions, and accessor<"name">(object) returns this reference in place of a real one.
  template<class T, auto Get, auto Set>
  struct bit_field {
    using value_type = std::remove_cvref_t<decltype(Get(std::declval<const T &>()))>;

    constexpr explicit bit_field(T &of) noexcept : object{of} {}

    constexpr operator value_type() const noexcept { return Get(object); }

    constexpr const bit_field &operator=(value_type value) const noexcept
      requires requires (T &target) { Set(target, value); }
    {
      Set(object, value);
      return *this;
    }

    // assigns the value, like a reference: without it this would be the deleted copy assignment
    constexpr const bit_field &operator=(const bit_field &other) const noexcept
      requires requires (T &target, value_type value) { Set(target, value); }
    {
      return *this = static_cast<value_type>(other);
    }

    bit_field(const bit_field &) = default;

  private:
    T &object;
  };

  template<class T, auto Get, auto Set>
  constexpr inline static auto bit_field_of = [] (T *object) noexcept { return bit_field<T, Get, Set>{*object}; };

  // Get reads the bit field of a const T &, Set writes it in a T &: see bit_field_accessor
  template<class T, static_string S, auto Get, auto Set>
  struct bit_field_access :
      unique_access<bit_field_of<T, Get, Set>, S>,
      unique_access<bit_field_of<const T, Get, Set>, S> {
  };

#if defined(__cpp_impl_reflection)
  // C++26 reflection. A member can be given by its reflection in place of its address:
  //   template struct access<^^A::member>;
  // A member that has no address, a bit field or a reference, is spliced. That is the language
  // itself: it needs neither a macro nor a compiler that looks away, so it is the same on every
  // compiler that has reflection. The name of such a member comes from the reflection too.
  template<auto R>
  concept reflection = std::same_as<decltype(R), std::meta::info>;

  enum class reflected_kind { address, static_member, bit_field, reference };

  consteval reflected_kind kind_of(std::meta::info r) {
    if (std::meta::is_static_member(r))
      return reflected_kind::static_member;
    if (std::meta::is_nonstatic_data_member(r)) {
      if (std::meta::is_bit_field(r))
        return reflected_kind::bit_field;
      if (std::meta::is_reference_type(std::meta::type_of(r)))
        return reflected_kind::reference;
    }
    return reflected_kind::address;
  }

  template<std::meta::info R>
  using reflected_class = typename [:std::meta::parent_of(R):];

  template<std::meta::info R>
  using reflected_type = typename [:std::meta::type_of(R):];

  template<std::meta::info R>
  constexpr inline static_string<std::meta::identifier_of(R).size() + 1> reflected_name{std::meta::identifier_of(R)};

  template<std::meta::info R>
  constexpr inline static auto reflected_get = [] (const reflected_class<R> &object) noexcept { return object.[:R:]; };

  // a const bit field has no setter: nullptr stands in for it
  template<std::meta::info R, bool = std::is_const_v<reflected_type<R>>>
  constexpr inline static auto reflected_set =
      [] (reflected_class<R> &object, reflected_type<R> value) noexcept { object.[:R:] = value; };

  template<std::meta::info R>
  constexpr inline static auto reflected_set<R, true> = nullptr;

  // The reference member of a const object is the same reference: T is the class, const or not
  template<std::meta::info R, class T>
  constexpr inline static auto reflected_reference =
      [] (T *object) noexcept -> reflected_type<R> { return object->[:R:]; };

  // a member that has an address: the same as if its address was given
  template<auto R>
    requires(reflection<R> && kind_of(R) == reflected_kind::address)
  struct access<R> : access<&[:R:]> {
  };

  // a static member: the reflection knows its class
  template<auto R>
    requires(reflection<R> && kind_of(R) == reflected_kind::static_member)
  struct access<R> : access<&[:R:], reflected_class<R>> {
  };

  template<auto R>
    requires(reflection<R> && kind_of(R) == reflected_kind::bit_field)
  struct access<R> : bit_field_access<reflected_class<R>, reflected_name<R>, reflected_get<R>, reflected_set<R>> {
  };

  template<auto R>
    requires(reflection<R> && kind_of(R) == reflected_kind::reference)
  struct access<R> :
      unique_access<reflected_reference<R, reflected_class<R>>, reflected_name<R>>,
      unique_access<reflected_reference<R, const reflected_class<R>>, reflected_name<R>> {
  };
#endif

  // A private type is in the registry as a static member of its class
  template<class T, class Base, static_string rename = "">
  struct type_access : overload_register<accessor_t<rename, Base>, type_entry<T>> {
  };

  template<class T, class Base>
  struct type_access<T, Base> : overload_register<accessor_t<type_name<T>(), Base>, type_entry<T>> {
  };

  template<static_string S, class Base>
  using type_accessor = std::remove_pointer_t<decltype(accessor_t<S, Base>{}())>;

  template<auto T, static_string S = name_impl<decltype(memptr{T}.ptr), memptr{T}.ptr>()>
  struct type_access_at : accessor_t<S> {
    friend constexpr auto contain_type(accessor_t<S>) {
      return static_cast<typename decltype(memptr{T})::class_type *>(nullptr);
    }
    friend constexpr auto member_type(accessor_t<S>) {
      return static_cast<typename decltype(memptr{T})::res_type *>(nullptr);
    }
  };

  template<static_string S>
  using type_accessor_at = std::remove_pointer_t<decltype(contain_type(accessor_t<S>{}))>;

  template<static_string S>
  using type_result_at = std::remove_pointer_t<decltype(member_type(accessor_t<S>{}))>;


#if defined(__clang__)
#define ACCESS_PRIVATE_GET_ARGE(...)
#define ACCESS_PRIVATE_GET_ARG0(M, x) M(x, t0)
#define ACCESS_PRIVATE_GET_ARG1(M, x, ...) M(x, t1), ACCESS_PRIVATE_GET_ARG0(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG2(M, x, ...) M(x, t2), ACCESS_PRIVATE_GET_ARG1(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG3(M, x, ...) M(x, t3), ACCESS_PRIVATE_GET_ARG2(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG4(M, x, ...) M(x, t4), ACCESS_PRIVATE_GET_ARG3(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG5(M, x, ...) M(x, t5), ACCESS_PRIVATE_GET_ARG4(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG6(M, x, ...) M(x, t6), ACCESS_PRIVATE_GET_ARG5(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG7(M, x, ...) M(x, t7), ACCESS_PRIVATE_GET_ARG6(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG8(M, x, ...) M(x, t8), ACCESS_PRIVATE_GET_ARG7(M, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARG9(M, x, ...) M(x, t9), ACCESS_PRIVATE_GET_ARG8(M, __VA_ARGS__)

#define ACCESS_PRIVATE_GET_ARG(i, ...) ACCESS_PRIVATE_GET_ARGX(i, __VA_ARGS__)
#define ACCESS_PRIVATE_GET_ARGX(i, ...) ACCESS_PRIVATE_GET_ARG##i(__VA_ARGS__)

#define ACCESS_PRIVATE_VA_NUM_ARGS(...) ACCESS_PRIVATE_VA_NUM_ARGS_IMPL(__VA_ARGS__ __VA_OPT__(,) 9,8,7,6,5,4,3,2,1,0,E)
#define ACCESS_PRIVATE_VA_NUM_ARGS_IMPL(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, N, ...) N

#define ACCESS_PRIVATE_FOREACH_ARG(M, ...) ACCESS_PRIVATE_GET_ARG(ACCESS_PRIVATE_VA_NUM_ARGS(__VA_ARGS__), M, __VA_ARGS__)
#define ACCESS_PRIVATE_DECLARE(type, name) type name
#define ACCESS_PRIVATE_FORWARD(type, name) std::forward<type>(name)

#define constructor(T, ...) [] (ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_DECLARE, __VA_ARGS__)) \
  noexcept(std::is_nothrow_constructible_v<T __VA_OPT__(,) __VA_ARGS__>) {                                          \
    return T{ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__)}; \
}

#define constructing_at(T, ...) [] (T* p __VA_OPT__(,) ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_DECLARE, __VA_ARGS__)) \
  noexcept(std::is_nothrow_constructible_v<T __VA_OPT__(,) __VA_ARGS__>) -> T& {                                         \
    return *new (p) T{ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__)};    \
}
#define destructing_at(T) [] (T& p) noexcept(std::is_nothrow_destructible_v<T>) { p.~T(); }

#define call_member_function_with(T, member, ...) \
template struct ::access_private::unique_access<[] (T* p __VA_OPT__(,) ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_DECLARE, __VA_ARGS__))\
  noexcept(noexcept(p->member(ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__))))\
  -> decltype(auto) {         \
    return p->member(ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__));  \
}, #member>

#define call_static_function_with(T, member, ...) \
template struct ::access_private::unique_access<[] (ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_DECLARE, __VA_ARGS__)) \
  noexcept(noexcept(T::member(ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__))))\
  -> decltype(auto) {         \
    return T::member(ACCESS_PRIVATE_FOREACH_ARG(ACCESS_PRIVATE_FORWARD, __VA_ARGS__));  \
}, #member, T>

#define lambda_member_accessor(LType, Member) \
   [] { static_assert(false, "Lambda member access is not supported in clang"); }

// The setter is a template of the value only: its body is looked at when a value is assigned, so a
// const bit field is fine as long as nothing writes it.
#define bit_field_accessor(T, member) \
template struct ::access_private::bit_field_access<T, #member, \
  [] (const T& p) noexcept { return p.member; }, \
  [] (T& p, auto v) noexcept -> decltype(void(p.member = v)) { p.member = v; }>

#elif not defined(_MSC_VER)
  template<class T, class ...Ts>
  constexpr inline static auto constructor_ = [] (Ts...ts) noexcept(std::is_nothrow_constructible_v<T, Ts...>) -> T { return T{std::forward<Ts>(ts)...}; };
  template<class T, class ...Ts>
  constexpr inline static auto construct_at_ = [] (T* p, Ts...ts)  noexcept(std::is_nothrow_constructible_v<T, Ts...>) -> T& { return *new (p) T{std::forward<Ts>(ts)...}; };
  template<class T>
  constexpr inline static auto destruct_at_ = [] (T& p)  noexcept(std::is_nothrow_destructible_v<T>) { p.~T(); };

#define constructor(T, ...) ::access_private::constructor_<T __VA_OPT__(,) __VA_ARGS__>
#define constructing_at(T, ...) ::access_private::construct_at_<T __VA_OPT__(,) __VA_ARGS__>
#define destructing_at(T) ::access_private::destruct_at_<T>

// gcc does not check the access of what an explicit instantiation instantiates on the way. The body
// that names the private member is in a specialization of a class template, which is declared where
// the macro stands. The class, the name of the member and the parameters are its arguments: they
// make it one of a kind, and the same one in every translation unit.
#define call_member_function_with(T, member, ...) \
    template<class, ::access_private::static_string, class, class, class ...> \
    struct access_private_call_member_; \
    template<class X, class ...Ts> \
    struct access_private_call_member_<T, #member, ::access_private::overload_list<__VA_ARGS__>, X, Ts...> { \
      constexpr static auto call = [] (X* p, Ts...ts) \
        noexcept(noexcept(p->member(std::forward<Ts>(ts)...))) -> decltype(auto) { \
          return p->member(std::forward<Ts>(ts)...); \
      }; \
    }; \
    template struct ::access_private::unique_access<access_private_call_member_< \
      T, #member, ::access_private::overload_list<__VA_ARGS__>, T __VA_OPT__(,) __VA_ARGS__>::call, #member>

#define call_static_function_with(T, member, ...) \
    template<class, ::access_private::static_string, class, class, class ...> \
    struct access_private_call_static_; \
    template<class X, class ...Ts> \
    struct access_private_call_static_<T, #member, ::access_private::overload_list<__VA_ARGS__>, X, Ts...> { \
      constexpr static auto call = [] (Ts...ts) \
        noexcept(noexcept(X::member(std::forward<Ts>(ts)...))) -> decltype(auto) { \
          return X::member(std::forward<Ts>(ts)...); \
      }; \
    }; \
    template struct ::access_private::unique_access<access_private_call_static_< \
      T, #member, ::access_private::overload_list<__VA_ARGS__>, T __VA_OPT__(,) __VA_ARGS__>::call, #member, T>

#define lambda_member_accessor(LType, Member) \
   template struct ::access_private::unique_access<&LType::__ ## Member, #Member>

// The last argument says whether the bit field is const: that one has no setter, nullptr stands in for it.
#define bit_field_accessor(T, member) \
    template<class, ::access_private::static_string, class, bool> \
    struct access_private_bit_field_; \
    template<class X> \
    struct access_private_bit_field_<T, #member, X, false> { \
      constexpr static auto get = [] (const X& p) noexcept { return p.member; }; \
      constexpr static auto set = [] (X& p, decltype(X::member) v) noexcept { p.member = v; }; \
    }; \
    template<class X> \
    struct access_private_bit_field_<T, #member, X, true> { \
      constexpr static auto get = [] (const X& p) noexcept { return p.member; }; \
      constexpr static std::nullptr_t set = nullptr; \
    }; \
    template struct ::access_private::bit_field_access<T, #member, \
      access_private_bit_field_<T, #member, T, std::is_const_v<decltype(T::member)>>::get, \
      access_private_bit_field_<T, #member, T, std::is_const_v<decltype(T::member)>>::set>

#else
#define constructor(T, ...) [] { static_assert(false, "Private constructor access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor"); }
#define constructing_at(T, ...) [] { static_assert(false, "Private constructor access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor"); }
#define destructing_at(T) [] { static_assert(false, "Private destructor access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor"); }
#define call_member_function_with(T, member, ...) [] { static_assert(false, "Unique member function access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor"); }
#define call_static_function_with(T, member, ...) [] { static_assert(false, "Unique static function access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor"); }

#define lambda_member_accessor(LType, Member) \
    template struct ::access_private::access<&LType::Member>

#define bit_field_accessor(T, member) \
    static_assert(false, "Bit field access is not supported in visual studio. Please upvote https://tinyurl.com/msvcconstructor")

#endif

// C++26: with reflection the bit field needs nothing of the above, on any compiler
#if defined(__cpp_impl_reflection)
#undef bit_field_accessor
#define bit_field_accessor(T, member) template struct ::access_private::access<^^T::member>
#endif

// On every compiler: the C-style cast in it is allowed to convert to a private base class
#define private_base(Derived, Base) ::access_private::cast_base_<Derived, Base>

}

#endif //ACCESS_PRIVATE_20_LIBRARY_H
