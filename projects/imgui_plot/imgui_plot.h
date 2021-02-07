#pragma once

#include "imgui.h"
#include "list.h"

struct Plot
{
    ArrayView<float> values;
    ImU32            color;
    const char *     name{nullptr};
};

typedef void(* plot_graph_fn)(const Array<float> &values, const Array<float> &nominal_values);
typedef void(* plot_curves_fn)(const Array<Plot> &plots);