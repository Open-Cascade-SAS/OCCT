# Test source files for TKMath
set(OCCT_TKMath_GTests_FILES_LOCATION "${CMAKE_CURRENT_LIST_DIR}")

set(OCCT_TKMath_GTests_FILES
  MathOpt_Lipschitz_Test.cxx
  MathSys_Newton_Test.cxx
  Bnd_B2_Test.cxx
  Bnd_B3_Test.cxx
  Bnd_BoundSortBox_Test.cxx
  Bnd_Box_Test.cxx
  Bnd_Box2d_Test.cxx
  Bnd_OBB_Test.cxx
  Bnd_Range_Test.cxx
  Bnd_Sphere_Test.cxx
  BSplCLib_Cache_Test.cxx
  BSplCLib_InsertKnots_Test.cxx
  BSplCLib_Periodic_Test.cxx
  BSplCLib_Test.cxx
  BSplSLib_Cache_Test.cxx
  BSplSLib_Test.cxx
  BVH_BinnedBuilder_Test.cxx
  BVH_Box_Test.cxx
  BVH_BuildQueue_Test.cxx
  BVH_LinearBuilder_Test.cxx
  BVH_DistanceField_Test.cxx
  BVH_PairDistance_Test.cxx
  BVH_QuickSorter_Test.cxx
  BVH_RadixSorter_Test.cxx
  BVH_Ray_Test.cxx
  BVH_ShapeSelect_Test.cxx
  BVH_SpatialMedianBuilder_Test.cxx
  BVH_SweepPlaneBuilder_Test.cxx
  BVH_Tools_Test.cxx
  BVH_Traverse_Test.cxx
  BVH_Triangulation_Test.cxx
  BVH_Tree_Test.cxx
  # Convert tests
  Convert_CircleToBSplineCurve_Test.cxx
  Convert_CompBezierCurvesToBSplineCurve_Test.cxx
  Convert_CompPolynomialToPoles_Test.cxx
  Convert_ConeToBSplineSurface_Test.cxx
  Convert_CylinderToBSplineSurface_Test.cxx
  Convert_EllipseToBSplineCurve_Test.cxx
  Convert_GridPolynomialToPoles_Test.cxx
  Convert_HyperbolaToBSplineCurve_Test.cxx
  Convert_ParabolaToBSplineCurve_Test.cxx
  Convert_SphereToBSplineSurface_Test.cxx
  Convert_TorusToBSplineSurface_Test.cxx
  CSLib_Test.cxx
  ElCLib_Test.cxx
  gp_Ax3_Test.cxx
  gp_Circ_Test.cxx
  gp_Dir_Test.cxx
  gp_Dir2d_Test.cxx
  gp_GTrsf_Test.cxx
  gp_Hypr_Test.cxx
  gp_Hypr2d_Test.cxx
  gp_Lin_Test.cxx
  gp_Mat_Test.cxx
  gp_Pln_Test.cxx
  gp_Pnt_Test.cxx
  gp_Pnt2d_Test.cxx
  gp_Quaternion_Test.cxx
  gp_Torus_Test.cxx
  gp_Trsf_Test.cxx
  gp_Vec_Test.cxx
  gp_Vec2d_Test.cxx
  gp_XYZ_Test.cxx
  # MathUtils tests
  MathUtils_Bracket_Test.cxx
  MathUtils_Functor_Test.cxx
  MathUtils_Matrix_Test.cxx
  MathUtils_Vector_Test.cxx
  # MathPoly tests
  MathPoly_Test.cxx
  MathPoly_Laguerre_Test.cxx
  # Poly tests
  Poly_ArrayOfNodes_Test.cxx
  # MathLin tests
  MathTest_Functions.hxx
  MathLin_Test.cxx
  MathLin_EigenSearch_Test.cxx
  # MathOpt tests
  MathOpt_1D_Test.cxx
  MathOpt_NDim_Test.cxx
  MathOpt_FRPR_Test.cxx
  MathOpt_Descent_Test.cxx
  MathOpt_Newton_Test.cxx
  MathOpt_PSO_Test.cxx
  MathOpt_SampledBrent_Test.cxx
  MathOpt_Uzawa_Test.cxx
  MathOpt_GlobOpt_Test.cxx
  # MathRoot tests
  MathRoot_Test.cxx
  MathRoot_Multiple_Test.cxx
  MathRoot_Trig_Test.cxx
  # MathInteg tests
  MathInteg_Test.cxx
  MathInteg_Kronrod_Test.cxx
  # MathSys tests
  MathSys_LM_Test.cxx
  MathSys_Newton2D_Test.cxx
  MathSys_Newton3D_Test.cxx
  MathSys_Newton4D_Test.cxx
  PLib_Test.cxx
  PLib_JacobiPolynomial_Test.cxx
  PLib_HermitJacobi_Test.cxx
  ElSLib_Test.cxx
  MathUtils_Domain_Test.cxx
  MathSys_LinearAlgebra_Test.cxx
)
