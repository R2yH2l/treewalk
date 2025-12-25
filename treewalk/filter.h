#pragma once

#ifndef _FILTER_H_
#define _FILTER_H_

#include <memory>
#include <functional>

namespace filter {

    /* forward declarations */
    template <typename T>
    class filter;

    /* alias for filter pointers for cleaner syntax */
    template <typename T>
    using filter_ptr = std::shared_ptr<filter<T>>;

    /* base filter interface */
    template <typename T>
    class filter {
    public:

        virtual ~filter() = default;
        virtual bool matches(const T& item) const = 0;
    };

    /* concrete filter from a predicate */
    template <typename T>
    class predicate_filter : public filter<T> {
        std::function<bool(const T&)> predicate;

    public:

        explicit predicate_filter(std::function<bool(const T&)> p) : predicate(p) {}
        bool matches(const T& item) const override { return predicate(item); }
    };

    /* helper function used to create a predicate filter */
    template <typename T>
    filter_ptr<T> make_filter(std::function<bool(const T&)> predicate) { return std::make_shared<predicate_filter<T>>(predicate); };

    /* Logical NOT filter */
    template <typename T>
    class not_filter : public filter<T> {
        filter_ptr<T> ref;

    public:

        not_filter(filter_ptr<T> ref) : ref(ref) {}
        bool matches(const T& item) const override { return !ref->matches(item); }
    };

    /* Logical AND filter */
    template <typename T>
    class and_filter : public filter<T> {
        filter_ptr<T> left;
        filter_ptr<T> right;

    public:

        and_filter(filter_ptr<T> left, filter_ptr<T> right) : left(left), right(right) {}
        bool matches(const T& item) const override { return left->matches(item) && right->matches(item); }
    };

    /* Logical OR filter */
    template <typename T>
    class or_filter : public filter<T> {
        filter_ptr<T> left;
        filter_ptr<T> right;

    public:

        or_filter(filter_ptr<T> left, filter_ptr<T> right) : left(left), right(right) {}
        bool matches(const T& item) const override { return left->matches(item) || right->matches(item); }
    };

    /* logical NOT operator overload */
    template <typename T>
    filter_ptr<T> operator!(const filter_ptr<T>& f) { return std::make_shared<not_filter<T>>(f); }

    /* logical AND operator overload */
    template <typename T>
    filter_ptr<T> operator&&(const filter_ptr<T>& lhs, const filter_ptr<T>& rhs) { return std::make_shared<and_filter<T>>(lhs, rhs); }

    /* logical OR operator overload */
    template <typename T>
    filter_ptr<T> operator||(const filter_ptr<T>& lhs, const filter_ptr<T>& rhs) { return std::make_shared<or_filter<T>>(lhs, rhs); }

}

#endif // !_FILTER_H_