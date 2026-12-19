// Added by Folio, 2026-12-19. See folio/README.md for build instructions.
// Exercise optimized queries against the general traversal used by all other visitors.
#include "comparison.h"
#include "findfunctor.h"
#include "layer.h"
#include "note.h"
#include "ossia.h"
#include "rest.h"
#include "staff.h"
#include "supplied.h"

#include <iostream>
#include <stdexcept>
#include <vector>

using namespace vrv;
static unsigned assertions = 0;
static void check(bool passed, const char *expression, int line)
{
    ++assertions;
    if (!passed) throw std::runtime_error("Mismatch at " + std::to_string(line) + ": " + expression);
}
#define CHECK(expr) check((expr), #expr, __LINE__)

struct Traced : public Comparison {
    ClassId target;
    std::vector<const Object *> calls;
    explicit Traced(ClassId target) : target(target) {}
    bool operator()(const Object *node) override
    {
        calls.push_back(node);
        return node->Is(target);
    }
};

static void compare(Object &root, ClassId target, int depth, bool direction)
{
    const Object &read = root;
    {
        Traced ref(target), actual(target);
        FindByComparisonFunctor expected(&ref);
        expected.SetDirection(direction);
        read.Process(expected, depth, true);
        CHECK(read.FindDescendantByComparison(&actual, depth, direction) == expected.GetElement());
        CHECK(ref.calls == actual.calls);
        CHECK(read.FindDescendantByType(target, depth, direction) == expected.GetElement());
        CHECK(root.FindDescendantByType(target, depth, direction) == expected.GetElement());
    }
    // Compare order and every comparison call, including calls before an early stop.
    for (const bool clear : {false, true}) {
        Traced ref(target), actual(target);
        ListOfObjects left, right;
        right.push_back(&root);
        if (!clear) left.push_back(&root);
        FindAllByComparisonFunctor expected(&ref, &left);
        expected.SetDirection(direction);
        root.Process(expected, depth, true);
        root.FindAllDescendantsByComparison(&right, &actual, depth, direction, clear);
        CHECK(left == right);
        CHECK(ref.calls == actual.calls);
        ref.calls.clear();
        actual.calls.clear();
        ListOfConstObjects leftConst, rightConst;
        rightConst.push_back(&root);
        if (!clear) leftConst.push_back(&root);
        FindAllConstByComparisonFunctor expectedConst(&ref, &leftConst);
        expectedConst.SetDirection(direction);
        read.Process(expectedConst, depth, true);
        read.FindAllDescendantsByComparison(&rightConst, &actual, depth, direction, clear);
        CHECK(leftConst == rightConst);
        CHECK(ref.calls == actual.calls);
    }
    for (const bool recurse : {false, true}) {
        ClassIdComparison match(target);
        ListOfObjects expected;
        FindAllByComparisonFunctor visit(&match, &expected);
        visit.SetContinueDepthSearchForMatches(recurse);
        root.Process(visit, depth, true);
        CHECK(root.FindAllDescendantsByType(target, recurse, depth) == expected);
        ListOfConstObjects expectedConst;
        FindAllConstByComparisonFunctor visitConst(&match, &expectedConst);
        visitConst.SetContinueDepthSearchForMatches(recurse);
        read.Process(visitConst, depth, true);
        CHECK(read.FindAllDescendantsByType(target, recurse, depth) == expectedConst);
    }
}

static void linkChildren(Object &parent, std::initializer_list<Object *> children)
{
    CHECK(parent.GetChildren().empty());
    parent.SetAsReferenceObject();
    for (Object *child : children) parent.GetChildrenForModification().push_back(child);
}

int main()
{
    Layer root, first, second, third;
    Staff one, two;
    Supplied wrapper, nested, alternative;
    Ossia variant;
    Note a, b, c, d, e, f;
    Rest r;
    first.SetN(1);
    second.SetN(2);
    // Reference-only children let the traversal exercise depth and visibility
    // independently of the importer's rules for legal parent/child pairs.
    linkChildren(root, { &a, &one, &variant, &wrapper, &f });
    linkChildren(one, { &first, &second });
    linkChildren(first, { &r, &b });
    linkChildren(second, { &c });
    linkChildren(variant, { &two, &d });
    linkChildren(two, { &third });
    linkChildren(wrapper, { &nested });
    linkChildren(nested, { &alternative });
    linkChildren(alternative, { &e });
    for (const auto vis : { Visible, Hidden }) {
        one.SetVisibility(vis);
        nested.SetVisibility(vis);
        std::vector<Object *> starts = { &root, &one, &wrapper, &nested, &variant, &first, &r };
        for (auto *start : starts)
            for (const auto direction : { FORWARD, BACKWARD })
                for (const int depth : { 0, 1, 2, 3, 4, UNLIMITED_DEPTH })
                    for (const auto kind : { NOTE, REST, STAFF, LAYER, SUPPLIED, OSSIA, TIE })
                        compare(*start, kind, depth, direction);
    }
    // A comparison can change value or be shared between filter lists.
    Traced nonTyped(NOTE);
    AttNIntegerComparison byLayer(LAYER, 1);
    Filters filters { &byLayer };
    CHECK(filters.Apply(&first));
    CHECK(!filters.Apply(&second));
    CHECK(filters.Apply(&r));
    byLayer.SetN(2);
    CHECK(!filters.Apply(&first));
    CHECK(filters.Apply(&second));
    filters.Add(&nonTyped);
    CHECK(!filters.Apply(&second));
    CHECK(filters.Apply(&a));
    filters.SetType(Filters::Type::AnyOf);
    CHECK(filters.Apply(&r));
    CHECK(!filters.Apply(&first));
    CHECK(filters.Apply(&second));
    filters.Clear();
    CHECK(!filters.Apply(&a));
    filters.SetType(Filters::Type::AllOf);
    CHECK(filters.Apply(&a));
    filters = { &nonTyped, &byLayer };
    auto copied = filters;
    CHECK(copied.Apply(&a));
    CHECK(!copied.Apply(&r));
    CHECK(!copied.Apply(&second));
    std::cout << assertions << " search and filter checks passed\n";
}
