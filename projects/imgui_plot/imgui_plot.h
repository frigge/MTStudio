#pragma once

#include "imgui.h"
#include "list.h"

struct Plot
{
    ArrayView<float> values;
    ImU32            color;
    const char *     name{nullptr};
};

void plot_curves(const Array<Plot> &plots);

void plot_graph(const Array<float> &values, const Array<float> &nominal_values);