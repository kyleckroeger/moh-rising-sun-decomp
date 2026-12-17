// Reconstructed from the pinned target. See docs/Matrix.md.
#include "game/MatrixProduct.h"

void CMatrix::Multiply(const CMatrix& a, const CMatrix& b) {
    MultiplyRows(row, a, b);
}
