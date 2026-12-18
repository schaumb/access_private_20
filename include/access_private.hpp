#ifndef ACCESS_PRIVATE_20_LIBRARY_H
#define ACCESS_PRIVATE_20_LIBRARY_H

#include <string_view>
#include <array>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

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

  // A C variadic function is registered as "name...". An accessor is found by the parameters of the
  // function, and those are the same for f(int) and f(int, ...): they could not both be "f".
  template<bool vararg, std::size_t N, class Tag>
  consteval auto overload_name(const static_string<N, Tag> &name) {
    if constexpr (vararg) {
      std::array<char, N + 3> res{};
      auto it = res.data();
      for (std::size_t i = 0; i + 1 < N; ++i)
        *it++ = name.arr[i];
      for (int i = 0; i < 3; ++i)
        *it++ = '.';
      return static_string<N + 3, Tag>{res};
    } else {
      return name;
    }
  }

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
      constexpr auto last = [] (std::string_view sv, std::size_t ix) {
        const auto word = [&] (std::string_view w) {
          const auto head = sv.substr(0, ix + 1);
          return head.size() > w.size() && head.ends_with(w) &&
            (head[head.size() - w.size() - 1] == ' ' || head[head.size() - w.size() - 1] == ')');
        };
        while (true) {
          while (true) {
            if (sv[ix] == ' ' || sv[ix] == '&')
              --ix;
            else if (word("const"))
              ix -= 5;
            else if (word("volatile") || word("noexcept"))
              ix -= 8;
            else
              break;
          }
          if (sv[ix] != ')')
            break;
          ix = before_brackets(sv, ix, '(', ')');
          // A function that returns a function pointer is "int (__cdecl *__cdecl X::name(void))(int)":
          // that was the parameter list of the returned function, the one of the member is inside.
          if (sv[ix] != ')' || ends_with_operator(sv, ix, "::operator "))
            break;
          --ix;
        }
        if (sv[ix] == '>' && !ends_with_operator(sv, ix, "::operator "))
          ix = before_brackets(sv, ix, '<', '>');
        return ix;
      } (sv, sv.find_last_not_of(" >(}", sv.size() - 6));
    constexpr std::string_view operator_suffix = "operator ";
#else
    constexpr std::string_view sv = __PRETTY_FUNCTION__;
    constexpr auto last = [] (std::string_view sv, std::size_t ix) {
      // what closes the signature is cut, and with that the end of operator() and operator[] too
      if (((sv[ix] == '(' && sv[ix + 1] == ')') || (sv[ix] == '[' && sv[ix + 1] == ']')) &&
          sv.substr(0, ix).ends_with("::operator"))
        return ix + 1;
      // gcc prints the template arguments of a static member function template
      if (sv[ix] == '>' && !ends_with_operator(sv, ix, "::operator"))
        return before_brackets(sv, ix, '<', '>');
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
// the overload registry has to ask whether a slot is taken before it takes it
#   pragma GCC diagnostic ignored "-Wsfinae-incomplete"
#   endif
#endif

  // Overload registry. What is registered for a name is also appended to a list, in the order of the
  // access<...> instantiations. A call that finds nothing registered for exactly its arguments reads
  // the list, and the compiler does the overload resolution on it.
  // Key is the accessor without arguments: accessor_t<S> for members, accessor_t<S, Class> for statics.
  template<class Key, std::size_t N>
  struct overload_slot {
    friend constexpr auto overload_at(overload_slot);
  };

  template<class Key, std::size_t N, class Acc>
  struct overload_fill {
    friend constexpr auto overload_at(overload_slot<Key, N>) { return static_cast<Acc *>(nullptr); }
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

  template<class Key, class Acc, std::size_t N = overload_count<Key, Acc>()>
  struct overload_register : overload_fill<Key, N, Acc> {
  };

  // A C variadic function is on two lists: with the other overloads of the name, and on its own as
  // "name...". For any other function the two keys are the same one.
  template<class Acc, class Key, class Named>
  struct overload_registers : overload_register<Key, Acc>, overload_register<Named, Acc> {
  };

  template<class Acc, class Key>
  struct overload_registers<Acc, Key, Key> : overload_register<Key, Acc> {
  };

  template<class ...Accs>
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

  // what is registered for exactly this accessor can be called with these arguments
  template<class Acc, class ...Ts>
  concept invocable_accessor = requires { std::invoke(get(Acc{}), std::declval<Ts>()...); };

  // The object of an exactly matching accessor: a pointer is taken by value, anything else by reference
  template<class First>
  using exact_object = std::conditional_t<std::is_pointer_v<std::remove_cvref_t<First>>,
      std::remove_cvref_t<First>, First &&>;

  template<static_string S, class First, class ...Ts>
  concept exact_member = invocable_accessor<accessor_t<S, exact_object<First>, Ts...>, exact_object<First>, Ts...>;

  template<class Key, class First, class ...Ts>
  struct member_lookup;

  template<class Key, class ...Ts>
  struct static_lookup;

  template<static_string S>
    requires(S != static_string{""})
  struct accessor_t<S> {
    friend constexpr auto contain_type(accessor_t);
    friend constexpr auto member_type(accessor_t);

    template<class First, class ...Ts>
      requires(std::is_pointer_v<std::remove_reference_t<First>>)
    constexpr auto operator()(First f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t<S, std::remove_reference_t<First>, Ts...>{})}.is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, std::remove_reference_t<First>, Ts...>{}), std::forward<First>(f), std::forward<Ts>(ts)...))
    {
      return std::invoke(get(accessor_t<S, std::remove_reference_t<First>, Ts...>{}),
        std::forward<First>(f), std::forward<Ts>(ts)...);
    }

    template<class First, class ...Ts>
      requires(std::is_class_v<std::remove_reference_t<First>>)
    constexpr auto operator()(First &&f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t<S, First &&, Ts...>{})}.is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, First &&, Ts...>{}), std::forward<First>(f), std::forward<Ts>(ts)...))
    {
      return std::invoke(get(accessor_t<S, First &&, Ts...>{}), std::forward<First>(f), std::forward<Ts>(ts)...);
    }

    // Nothing is registered for exactly these arguments: the member is looked up the way the compiler
    // would do it. It may be in a base class of the object (even a private one), and the arguments
    // may need a conversion to get to the parameters.
    template<class First, class ...Ts>
      requires(!exact_member<S, First, Ts...> &&
        requires { member_lookup<accessor_t, First, Ts...>{}(std::declval<First>(), std::declval<Ts>()...); })
    constexpr decltype(auto) operator()(First &&f, Ts &&... ts) const
      noexcept(noexcept(member_lookup<accessor_t, First, Ts...>{}(std::declval<First>(), std::declval<Ts>()...)))
    {
      return member_lookup<accessor_t, First, Ts...>{}(std::forward<First>(f), std::forward<Ts>(ts)...);
    }
  };

  template<static_string S, class A, class ...Args>
    requires(S != static_string{""} && std::is_reference_v<A>)
  struct accessor_t<S, A, Args...> : accessor_t<S> {
    friend constexpr auto get(accessor_t);

    template<class ...Ts>
      requires(invocable_accessor<accessor_t, A, Ts...>)
    constexpr decltype(auto) operator()(A f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t{})}.is_noexcept)
    {
      return std::invoke(get(accessor_t{}), std::forward<A>(f), std::forward<Ts>(ts)...);
    }

    // the name is spelled without "...", but only the C variadic function takes these arguments
    template<class ...Ts>
      requires(!invocable_accessor<accessor_t, A, Ts...> &&
        invocable_accessor<accessor_t<overload_name<true>(S), A, Args...>, A, Ts...>)
    constexpr decltype(auto) operator()(A f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t<overload_name<true>(S), A, Args...>{})}.is_noexcept)
    {
      return std::invoke(get(accessor_t<overload_name<true>(S), A, Args...>{}),
        std::forward<A>(f), std::forward<Ts>(ts)...);
    }
  };

  template<static_string S, class A, class ...Args>
    requires(S != static_string{""} && std::is_pointer_v<A>)
  struct accessor_t<S, A, Args...> :
        accessor_t<S, std::remove_pointer_t<A>&, Args...>,
        accessor_t<S, std::remove_pointer_t<A>&&, Args...> {
    // What the two base classes get is defined together with this one, in pointer_access. A call
    // instantiates this class to ask whether anything is registered for it: a definition here would
    // be there for the base classes even when the answer is no.
    friend constexpr auto get(accessor_t);

    template<class ...Ts>
      requires(invocable_accessor<accessor_t, A, Ts...>)
    constexpr decltype(auto) operator()(A f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t{})}.is_noexcept)
    {
      return std::invoke(get(accessor_t{}), f, std::forward<Ts>(ts)...);
    }

    // the name is spelled without "...", but only the C variadic function takes these arguments
    template<class ...Ts>
      requires(!invocable_accessor<accessor_t, A, Ts...> &&
        invocable_accessor<accessor_t<overload_name<true>(S), A, Args...>, A, Ts...>)
    constexpr decltype(auto) operator()(A f, Ts &&... ts) const
      noexcept(memptr{get(accessor_t<overload_name<true>(S), A, Args...>{})}.is_noexcept)
    {
      return std::invoke(get(accessor_t<overload_name<true>(S), A, Args...>{}), f, std::forward<Ts>(ts)...);
    }
  };

  template<static_string S, class Base>
    requires(S != static_string{""} && std::is_class_v<Base>)
  struct accessor_t<S, Base> {
    friend constexpr auto get(accessor_t);

    template<class ...Ts>
      requires(std::is_function_v<std::remove_pointer_t<decltype(get(accessor_t<S, Base, Ts...>{}))>>)
    constexpr auto operator()(Ts &&... ts) const
    noexcept(freeptr{get(accessor_t<S, Base, Ts...>{})}.is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, Base, Ts...>{}), std::forward<Ts>(ts)...))
    {
      return std::invoke(get(accessor_t<S, Base, Ts...>{}), std::forward<Ts>(ts)...);
    }

    template<class ...Ts>
      requires(!std::is_function_v<std::remove_pointer_t<decltype(get(accessor_t<S, Base, Ts...>{}))>> &&
            sizeof...(Ts) == 0)
    constexpr auto operator()(Ts &&...) const noexcept
          -> decltype(*get(accessor_t<S, Base, Ts...>{})) {
      return *get(accessor_t<S, Base, Ts...>{});
    }

    // nothing is registered for exactly these arguments: overload resolution on what is registered
    template<class ...Ts>
        requires(!requires { get(accessor_t<S, Base, Ts...>{}); } &&
          requires { static_lookup<accessor_t, Ts...>{}(std::declval<Ts>()...); })
    constexpr decltype(auto) operator()(Ts &&... ts) const
      noexcept(noexcept(static_lookup<accessor_t, Ts...>{}(std::declval<Ts>()...)))
    {
      return static_lookup<accessor_t, Ts...>{}(std::forward<Ts>(ts)...);
    }
  };


  template<static_string S, class Base, class ...Args>
    requires(S != static_string{""} && std::is_class_v<Base> && sizeof...(Args) > 0)
  struct accessor_t<S, Base, Args...> {
    friend constexpr auto get(accessor_t);

    template<class ...Ts>
      requires(invocable_accessor<accessor_t, Ts...>)
    constexpr decltype(auto) operator()(Ts &&... ts) const
      noexcept(freeptr{get(accessor_t{})}.is_noexcept) {
      return std::invoke(get(accessor_t{}), std::forward<Ts>(ts)...);
    }

    // the name is spelled without "...", but only the C variadic function takes these arguments
    template<class ...Ts>
      requires(!invocable_accessor<accessor_t, Ts...> &&
        invocable_accessor<accessor_t<overload_name<true>(S), Base, Args...>, Ts...>)
    constexpr decltype(auto) operator()(Ts &&... ts) const
      noexcept(freeptr{get(accessor_t<overload_name<true>(S), Base, Args...>{})}.is_noexcept) {
      return std::invoke(get(accessor_t<overload_name<true>(S), Base, Args...>{}), std::forward<Ts>(ts)...);
    }
  };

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

  // repeats the access on the base class Owner of the object
  template<static_string S, class Owner>
  struct via_base {
    template<class First, class ...Ts>
    constexpr auto operator()(First &&f, Ts &&... ts) const
      noexcept(noexcept(accessor_t<S>{}(as_base<Owner>(std::forward<First>(f)), std::forward<Ts>(ts)...)))
      -> decltype(accessor_t<S>{}(as_base<Owner>(std::forward<First>(f)), std::forward<Ts>(ts)...))
    {
      return accessor_t<S>{}(as_base<Owner>(std::forward<First>(f)), std::forward<Ts>(ts)...);
    }
  };

  template<class ...Fs>
  struct overload_set : Fs... {
    using Fs::operator()...;
  };

  // an overload that takes no part: the using-declaration of overload_set still needs a name to find
  template<class Acc>
  struct no_candidate {
    void operator()(no_candidate) const = delete;
  };

  // A registered member as an ordinary function, for the overload resolution of the compiler.
  template<class Acc, bool vararg = decltype(memptr{get(Acc{})})::has_vararg>
  struct member_candidate;

  template<static_string S, class A, class ...Args>
  struct member_candidate<accessor_t<S, A, Args...>, false> {
    constexpr auto operator()(A f, Args ...args) const
      noexcept(decltype(memptr{get(accessor_t<S, A, Args...>{})})::is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, A, Args...>{}), std::forward<A>(f), std::forward<Args>(args)...))
    {
      return std::invoke(get(accessor_t<S, A, Args...>{}), std::forward<A>(f), std::forward<Args>(args)...);
    }
  };

  // The C variadic one is a template: for the same arguments the compiler prefers f(int) to f(int, ...)
  template<static_string S, class A, class ...Args>
  struct member_candidate<accessor_t<S, A, Args...>, true> {
    template<class ...Va>
    constexpr auto operator()(A f, Args ...args, Va &&... va) const
      noexcept(decltype(memptr{get(accessor_t<S, A, Args...>{})})::is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, A, Args...>{}), std::forward<A>(f), std::forward<Args>(args)...,
                              std::forward<Va>(va)...))
    {
      return std::invoke(get(accessor_t<S, A, Args...>{}), std::forward<A>(f), std::forward<Args>(args)...,
                         std::forward<Va>(va)...);
    }
  };

  template<class Acc>
  struct member_candidates;

  // registered with a reference: a ref-qualified member function
  template<static_string S, class A, class ...Args>
    requires(std::is_reference_v<A>)
  struct member_candidates<accessor_t<S, A, Args...>> : member_candidate<accessor_t<S, A, Args...>> {
  };

  // registered with a pointer: it is there for lvalues and rvalues too
  template<static_string S, class A, class ...Args>
    requires(std::is_pointer_v<A>)
  struct member_candidates<accessor_t<S, A, Args...>> : overload_set<
      member_candidate<accessor_t<S, A, Args...>>,
      member_candidate<accessor_t<S, std::remove_pointer_t<A> &, Args...>>,
      member_candidate<accessor_t<S, std::remove_pointer_t<A> &&, Args...>>> {
  };

  template<class Acc>
  struct accessor_object;

  template<static_string S, class A, class ...Args>
  struct accessor_object<accessor_t<S, A, Args...>> {
    using type = A;
  };

  // the class an accessor is registered for
  template<class Acc>
  using owner_of = object_class<typename accessor_object<Acc>::type>;

  // Owner has the name, and hides it in every other base class of D that has it too
  template<class D, class Owner, class ...Accs>
  constexpr inline bool is_owner = std::is_base_of_v<Owner, D> &&
      ((!std::is_base_of_v<owner_of<Accs>, D> || std::is_base_of_v<owner_of<Accs>, Owner>) && ...);

  // The class where the compiler finds the name, looking from D: D itself, or a base class of it.
  // void if the name is not there, or it is in more than one base class.
  template<class D, class List, class ...Accs>
  struct overload_owner : std::type_identity<void> {
  };

  template<class D, class ...All, class Acc, class ...Accs>
  struct overload_owner<D, overload_list<All...>, Acc, Accs...> : std::conditional_t<
      is_owner<D, owner_of<Acc>, All...>,
      std::type_identity<owner_of<Acc>>,
      overload_owner<D, overload_list<All...>, Accs...>> {
  };

  // the name is in a base class of the object
  template<static_string S, class Owner, class Object, class ...Accs>
  struct member_target : via_base<S, Owner> {
  };

  // the name is nowhere
  template<static_string S, class Object, class ...Accs>
  struct member_target<S, void, Object, Accs...> {
  };

  // the name is in the class of the object: every overload of that class is a candidate
  template<static_string S, class Owner, class ...Accs>
  struct member_target<S, Owner, Owner, Accs...> : overload_set<
      std::conditional_t<std::is_same_v<Owner, owner_of<Accs>>, member_candidates<Accs>, no_candidate<Accs>>...> {
  };

  template<class Key, class List, class First>
  struct member_overloads;

  template<static_string S, class ...Accs, class First>
  struct member_overloads<accessor_t<S>, overload_list<Accs...>, First> : member_target<S,
      typename overload_owner<object_class<First>, overload_list<Accs...>, Accs...>::type,
      object_class<First>, Accs...> {
  };

  template<class Key, class First, class ...Ts>
  struct member_lookup : member_overloads<Key, overloads<Key, lookup<First, Ts...>>, First> {
  };

  // A registered static function as an ordinary function, for the overload resolution of the compiler.
  template<class Acc, bool vararg = decltype(freeptr{get(Acc{})})::has_vararg>
  struct static_candidate;

  template<static_string S, class Base, class ...Args>
  struct static_candidate<accessor_t<S, Base, Args...>, false> {
    constexpr auto operator()(Args ...args) const
      noexcept(decltype(freeptr{get(accessor_t<S, Base, Args...>{})})::is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, Base, Args...>{}), std::forward<Args>(args)...))
    {
      return std::invoke(get(accessor_t<S, Base, Args...>{}), std::forward<Args>(args)...);
    }
  };

  template<static_string S, class Base, class ...Args>
  struct static_candidate<accessor_t<S, Base, Args...>, true> {
    template<class ...Va>
    constexpr auto operator()(Args ...args, Va &&... va) const
      noexcept(decltype(freeptr{get(accessor_t<S, Base, Args...>{})})::is_noexcept)
      -> decltype(std::invoke(get(accessor_t<S, Base, Args...>{}), std::forward<Args>(args)...,
                              std::forward<Va>(va)...))
    {
      return std::invoke(get(accessor_t<S, Base, Args...>{}), std::forward<Args>(args)..., std::forward<Va>(va)...);
    }
  };

  // a static variable is registered too, but there is nothing to call on it
  template<class Acc>
  using static_candidates = std::conditional_t<
      std::is_function_v<std::remove_pointer_t<decltype(get(Acc{}))>>, static_candidate<Acc>, no_candidate<Acc>>;

  template<class Key, class List>
  struct static_overloads;

  template<class Key, class ...Accs>
  struct static_overloads<Key, overload_list<Accs...>> : overload_set<static_candidates<Accs>...> {
  };

  template<class Key, class ...Ts>
  struct static_lookup : static_overloads<Key, overloads<Key, lookup<Ts...>>> {
  };

#if not defined(__clang__) and defined(__GNUC__)
#   pragma GCC diagnostic pop
#endif


  // str is the name of the member, name is what its accessor is registered as: see overload_name
  template<auto T, class = void, class Type = decltype(T),
            auto str = name_impl<decltype(T.ptr), T.ptr>(),
            auto name = overload_name<Type::has_vararg>(static_string{str})
            >
  struct access_impl;

  template<auto T, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args,
            auto str, auto name> requires(std::is_reference_v<Class>)
  struct access_impl<T, void, memptr<Ptr, Res, Class, noexc, varg, Args...>, str, name> :
      accessor_t<name, Class, Args...>,
      overload_registers<accessor_t<name, Class, Args...>, accessor_t<str>, accessor_t<name>> {
    friend constexpr auto get(accessor_t<name, Class, Args...>) { return memptr{+T}.ptr; }
  };

  // What is registered for a pointer to the object is there for an lvalue and an rvalue of it too
  template<auto T, auto name, class Class, class ...Args>
  struct pointer_access : accessor_t<name, Class, Args...> {
    using rptr = std::remove_pointer_t<Class>;

    friend constexpr auto get(accessor_t<name, Class, Args...>) { return memptr{+T}.ptr; }

    friend constexpr auto get(accessor_t<name, rptr &, Args...>) {
      if constexpr (std::is_member_pointer_v<decltype(memptr{+T}.ptr)>)
        return memptr{+T}.ptr;
      else
        return +[] (rptr &this_, Args &&... args) {
          return std::invoke(memptr{+T}.ptr, std::addressof(this_), std::forward<Args>(args)...);
        };
    }

    friend constexpr auto get(accessor_t<name, rptr &&, Args...>) {
      if constexpr (std::is_member_pointer_v<decltype(memptr{+T}.ptr)>)
        return memptr{+T}.ptr;
      else
        return +[] (rptr &&this_, Args &&... args) {
          return std::invoke(memptr{+T}.ptr, std::addressof(this_), std::forward<Args>(args)...);
        };
    }
  };

  template<auto T, class Ptr, class Res, class Class, bool noexc, bool varg, class ...Args,
            auto str, auto name> requires(std::is_pointer_v<Class>)
  struct access_impl<T, void, memptr<Ptr, Res, Class, noexc, varg, Args...>, str, name> :
      pointer_access<T, name, Class, Args...>,
      overload_registers<accessor_t<name, Class, Args...>, accessor_t<str>, accessor_t<name>> {
  };


  // A data member has no overloads: one entry in the registry is enough to find its class
  template<auto T, class Ptr, class Res, class Class,
            auto str, auto name> requires(std::is_class_v<Class>)
  struct access_impl<T, void, memptr<Ptr, Res, Class, true, false>, str, name> :
      pointer_access<T, name, Class *>,
      pointer_access<T, name, const Class *>,
      pointer_access<T, name, volatile Class *>,
      pointer_access<T, name, const volatile Class *>,
      overload_register<accessor_t<str>, accessor_t<name, Class *>> {
  };

  template<auto T, class Base, class Ptr, class Res, bool noexc, bool varg, class ...Args,
            auto str, auto name>
    requires(!std::is_void_v<Base>)
  struct access_impl<T, Base, freeptr<Ptr, Res, noexc, varg, Args...>, str, name> :
      accessor_t<name, Base, Args...>,
      overload_registers<accessor_t<name, Base, Args...>, accessor_t<str, Base>, accessor_t<name, Base>> {
    friend constexpr auto get(accessor_t<name, Base, Args...>) { return freeptr{+T}.ptr; }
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

  template<class T, class Base, static_string rename = "">
  struct type_access
      : accessor_t<rename, Base> {
    friend constexpr auto get(accessor_t<rename, Base>) {
      return static_cast<T *>(nullptr);
    }
  };

  template<class T, class Base>
  struct type_access<T, Base>
      : accessor_t<type_name<T>(), Base> {
    friend constexpr auto get(accessor_t<type_name<T>(), Base>) {
      return static_cast<T *>(nullptr);
    }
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
// that names the private member is a variable template of the place where the macro stands: its
// name is made unique, and it is static, as another translation unit may get the same name.
#define ACCESS_PRIVATE_CAT_(a, b) a ## b
#define ACCESS_PRIVATE_CAT(a, b) ACCESS_PRIVATE_CAT_(a, b)

#define ACCESS_PRIVATE_CALL_MEMBER(id, T, member, ...) \
    template<class X, class ...Ts> \
    constexpr static auto ACCESS_PRIVATE_CAT(access_private_call_, id) = [] (X* p, Ts...ts) \
      noexcept(noexcept(p->member(std::forward<Ts>(ts)...))) -> decltype(auto) { \
        return p->member(std::forward<Ts>(ts)...); \
    };                                            \
    template struct ::access_private::unique_access< \
      ACCESS_PRIVATE_CAT(access_private_call_, id)<T __VA_OPT__(,) __VA_ARGS__>, #member>

#define ACCESS_PRIVATE_CALL_STATIC(id, T, member, ...) \
    template<class X, class ...Ts> \
    constexpr static auto ACCESS_PRIVATE_CAT(access_private_call_, id) = [] (Ts...ts) \
      noexcept(noexcept(X::member(std::forward<Ts>(ts)...))) -> decltype(auto) { \
        return X::member(std::forward<Ts>(ts)...); \
    };                                            \
    template struct ::access_private::unique_access< \
      ACCESS_PRIVATE_CAT(access_private_call_, id)<T __VA_OPT__(,) __VA_ARGS__>, #member, T>

// A const bit field has no setter: nullptr stands in for it.
#define ACCESS_PRIVATE_BIT_FIELD(id, T, member) \
    template<class X> \
    constexpr static auto ACCESS_PRIVATE_CAT(access_private_get_, id) = [] (const X& p) noexcept { return p.member; }; \
    template<class X, bool = std::is_const_v<decltype(X::member)>> \
    constexpr static auto ACCESS_PRIVATE_CAT(access_private_set_, id) = \
      [] (X& p, decltype(X::member) v) noexcept { p.member = v; }; \
    template<class X> \
    constexpr static auto ACCESS_PRIVATE_CAT(access_private_set_, id)<X, true> = nullptr; \
    template struct ::access_private::bit_field_access<T, #member, \
      ACCESS_PRIVATE_CAT(access_private_get_, id)<T>, ACCESS_PRIVATE_CAT(access_private_set_, id)<T>>

#define call_member_function_with(T, member, ...) \
    ACCESS_PRIVATE_CALL_MEMBER(__COUNTER__, T, member __VA_OPT__(,) __VA_ARGS__)

#define call_static_function_with(T, member, ...) \
    ACCESS_PRIVATE_CALL_STATIC(__COUNTER__, T, member __VA_OPT__(,) __VA_ARGS__)

#define lambda_member_accessor(LType, Member) \
   template struct ::access_private::unique_access<&LType::__ ## Member, #Member>

#define bit_field_accessor(T, member) ACCESS_PRIVATE_BIT_FIELD(__COUNTER__, T, member)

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

// On every compiler: the C-style cast in it is allowed to convert to a private base class
#define private_base(Derived, Base) ::access_private::cast_base_<Derived, Base>

}

#endif //ACCESS_PRIVATE_20_LIBRARY_H
