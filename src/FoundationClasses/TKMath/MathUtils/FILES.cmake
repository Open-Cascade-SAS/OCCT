# Source files for MathUtils package
set(OCCT_MathUtils_FILES_LOCATION "${CMAKE_CURRENT_LIST_DIR}")

set(OCCT_MathUtils_FILES
  # Types and configuration
  MathUtils_Types.hxx
  MathUtils_Config.hxx
  MathUtils_Domain.hxx
  # Numerical containers
  MathUtils_VectorBase.hxx
  MathUtils_VectorBase.lxx
  MathUtils_Vector.hxx
  MathUtils_IntegerVector.hxx
  MathUtils_Matrix.hxx
  MathUtils_Matrix.lxx
  MathUtils_Matrix.cxx
  # Core utilities
  MathUtils_Core.hxx
  MathUtils_Random.hxx
  MathUtils_Bracket.hxx
  MathUtils_BullardGenerator.hxx
  MathUtils_Gauss.hxx
  MathUtils_Gauss.cxx
  MathUtils_Deriv.hxx
  MathUtils_Finite.hxx
  MathUtils_Poly.hxx
  MathUtils_GaussKronrodWeights.hxx
  MathUtils_GaussKronrodWeights.cxx
  MathUtils_GaussTable.pxx
  MathUtils_KronrodTable.pxx
  MathUtils_JacobiMatrixRule.pxx
  # Functors
  MathUtils_FunctorScalar.hxx
  MathUtils_FunctorVector.hxx
)
