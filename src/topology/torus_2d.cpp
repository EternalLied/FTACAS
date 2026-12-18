/******************************************************************************
This source code is licensed under the MIT license found in the
LICENSE file in the root directory of this source tree.

Copyright (c) 2022-2025 Intel Corporation
Copyright (c) 2022-2025 Georgia Institute of Technology
*******************************************************************************/

#include <cassert>
#include <tacos/topology/torus_2d.h>

using namespace tacos;

Torus2D::Torus2D(const int width,
                 const int height,
                 const Bandwidth bandwidth,
                 const Latency latency) noexcept
    : Topology() {
    assert(width > 0);
    assert(height > 0);
    assert(bandwidth > 0);
    assert(latency >= 0);

    // compute NPUs count
    setNpusCount_(width * height);

    // connect x-axis wise
    for (auto row = 0; row < height; ++row) {
        for (auto col = 0; col < (width - 1); ++col) {
            const auto src = (row * width) + col;
            const auto dest = src + 1;
            addPhysLink(deviceNode(src), deviceNode(dest), bandwidth, latency);
            addPhysLink(deviceNode(dest), deviceNode(src), bandwidth, latency);
        }

        // wrap-around
        const auto src = (row * width) + (width - 1);
        const auto dest = (row * width);
        addPhysLink(deviceNode(src), deviceNode(dest), bandwidth, latency);
        addPhysLink(deviceNode(dest), deviceNode(src), bandwidth, latency);
    }

    // connect y-axis wise
    for (auto col = 0; col < width; ++col) {
        for (auto row = 0; row < (height - 1); ++row) {
            const auto src = (row * width) + col;
            const auto dest = src + width;
            addPhysLink(deviceNode(src), deviceNode(dest), bandwidth, latency);
            addPhysLink(deviceNode(dest), deviceNode(src), bandwidth, latency);
        }

        // wrap-around
        const auto src = ((height - 1) * width) + col;
        const auto dest = col;
        addPhysLink(deviceNode(src), deviceNode(dest), bandwidth, latency);
        addPhysLink(deviceNode(dest), deviceNode(src), bandwidth, latency);
    }
}
