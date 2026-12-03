#include "ViewConstants.hpp"
#include <cmath>
#include <utility>

namespace rt
{
    namespace
    {
        // in double: world translations are large beside the rotation
        bool invert(const float (&matrix)[16], float (&inverse)[16])
        {
            double rows[4][8]{};
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c)
                {
                    rows[r][c] = matrix[r * 4 + c];
                    rows[r][c + 4] = r == c;
                }
            for (int column = 0; column < 4; ++column)
            {
                int pivot = column;
                for (int r = column + 1; r < 4; ++r)
                    if (std::abs(rows[r][column]) > std::abs(rows[pivot][column]))
                        pivot = r;
                if (!(std::abs(rows[pivot][column]) > 1e-12))
                    return false;
                std::swap(rows[column], rows[pivot]);
                const double divisor = rows[column][column];
                for (double& value : rows[column])
                    value /= divisor;
                for (int r = 0; r < 4; ++r)
                {
                    if (r == column)
                        continue;
                    const double factor = rows[r][column];
                    for (int c = 0; c < 8; ++c)
                        rows[r][c] -= factor * rows[column][c];
                }
            }
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c)
                {
                    inverse[r * 4 + c] = static_cast<float>(rows[r][c + 4]);
                    if (!std::isfinite(inverse[r * 4 + c]))
                        return false;
                }
            return true;
        }
    }

    bool ViewConstants::from(const blackout::SceneFrame& frame, ViewConstants& out)
    {
        const auto& p = frame.Camera.Projection;
        out = { {}, { p[0], p[5], p[8], p[9] }, { p[10], p[14], frame.MinDepth, frame.MaxDepth }, { frame.ViewLeft, frame.ViewTop, frame.ViewWidth, frame.ViewHeight }, {} };
        return p[0] != 0 && p[5] != 0 && p[14] != 0 && frame.MaxDepth > frame.MinDepth && frame.ViewWidth > 0 && frame.ViewHeight > 0 &&
               invert(frame.Camera.View, out.ViewToWorld);
    }
}
