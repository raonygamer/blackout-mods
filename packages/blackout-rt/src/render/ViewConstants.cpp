#include "ViewConstants.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace rt
{
    namespace
    {
        // World to view is a rigid or scaled basis followed by a translation, over row vectors, so its inverse
        // is the inverse basis followed by the translation carried back through it. In double because world
        // translations are large beside the basis.
        bool invertAffine(const float (&matrix)[16], float (&inverse)[16])
        {
            if (matrix[3] != 0 || matrix[7] != 0 || matrix[11] != 0 || matrix[15] != 1)
                return false;
            const auto row = [&](int index)
            {
                return std::array<double, 3>{ matrix[index * 4], matrix[index * 4 + 1], matrix[index * 4 + 2] };
            };
            const auto cross = [](const std::array<double, 3>& a, const std::array<double, 3>& b)
            {
                return std::array<double, 3>{ a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
            };
            // the inverse basis has these as its columns, over the determinant
            const std::array<std::array<double, 3>, 3> columns{ cross(row(1), row(2)), cross(row(2), row(0)), cross(row(0), row(1)) };
            const auto first = row(0);
            const double determinant = first[0] * columns[0][0] + first[1] * columns[0][1] + first[2] * columns[0][2];
            if (!(std::abs(determinant) > 1e-12))
                return false;
            const auto translation = row(3);
            for (int column = 0; column < 3; ++column)
            {
                double carried = 0;
                for (int r = 0; r < 3; ++r)
                {
                    const double value = columns[column][r] / determinant;
                    inverse[r * 4 + column] = static_cast<float>(value);
                    carried -= translation[r] * value;
                }
                inverse[12 + column] = static_cast<float>(carried);
                inverse[column * 4 + 3] = 0;
            }
            inverse[15] = 1;
            return std::ranges::all_of(inverse, [](float value)
            {
                return std::isfinite(value);
            });
        }
    }

    bool ViewConstants::from(const blackout::SceneFrame& frame, ViewConstants& out)
    {
        const auto& p = frame.Camera.Projection;
        out = { {}, { p[0], p[5], p[8], p[9] }, { p[10], p[14], frame.MinDepth, frame.MaxDepth }, { frame.ViewLeft, frame.ViewTop, frame.ViewWidth, frame.ViewHeight }, {} };
        return p[0] != 0 && p[5] != 0 && p[14] != 0 && frame.MaxDepth > frame.MinDepth && frame.ViewWidth > 0 && frame.ViewHeight > 0 &&
               invertAffine(frame.Camera.View, out.ViewToWorld);
    }
}
