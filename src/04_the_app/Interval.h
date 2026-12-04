#pragma once

#include <meadow/cppext.h>
#include <meadow/math.h>

template<class T>
struct Interval {
    T b, e;
    T length() const
    {
        return e - b;
    }
    bool operator==(const Interval<T>& iv) const = default;
};

template<class T>
NODIS bool contained_by_with_margin(const Interval<T>& containee, const Interval<T>& container, T margin)
{
    return container.b + margin <= containee.b && containee.e <= container.e - margin;
}

template<class T>
NODIS bool contains_with_margin(const Interval<T>& container, const Interval<T>& containee, T margin)
{
    return contained_by_with_margin(containee, container, margin);
}

template<class T>
NODIS bool contains_epsilon(const Interval<T>& iv, T x, T eps)
{
    return in_cc_range(x, iv.b - eps, iv.e + eps);
}
