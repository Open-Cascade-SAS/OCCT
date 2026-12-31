// Copyright (c) 1999-2014 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

// AdvApp2Var_MathBase.hxx
#ifndef AdvApp2Var_MathBase_HeaderFile
#define AdvApp2Var_MathBase_HeaderFile

#include <Standard_Macro.hxx>

class AdvApp2Var_MathBase
{
public:
  ///
  Standard_EXPORT static int mmapcmp_(int*, int*, int*, double*, double*);

  Standard_EXPORT static int mmdrc11_(int*, int*, int*, double*, double*, double*);

  Standard_EXPORT static int mmfmca9_(int*, int*, int*, int*, int*, int*, double*, double*);

  Standard_EXPORT static int mmaperx_(int*    ncofmx,
                                      int*    ndimen,
                                      int*    ncoeff,
                                      int*    iordre,
                                      double* crvjac,
                                      int*    ncfnew,
                                      double* ycvmax,
                                      double* errmax,
                                      int*    iercod);

  Standard_EXPORT static int mmeps1_(double* epsilo);

  Standard_EXPORT static int mmfmca8_(const int* ndimen,
                                      const int* ncoefu,
                                      const int* ncoefv,
                                      const int* ndimax,
                                      const int* ncfumx,
                                      const int* ncfvmx,
                                      double*    tabini,
                                      double*    tabres);

  Standard_EXPORT static int mmfmtb1_(int*    maxsz1,
                                      double* table1,
                                      int*    isize1,
                                      int*    jsize1,
                                      int*    maxsz2,
                                      double* table2,
                                      int*    isize2,
                                      int*    jsize2,
                                      int*    iercod);

  Standard_EXPORT static int mmjaccv_(const int*    ncoef,
                                      const int*    ndim,
                                      const int*    ider,
                                      const double* crvlgd,
                                      double*       polaux,
                                      double*       crvcan);

  Standard_EXPORT static int mmmpocur_(int*    ncofmx,
                                       int*    ndim,
                                       int*    ndeg,
                                       double* courbe,
                                       double* tparam,
                                       double* tabval);

  Standard_EXPORT static int mmrtptt_(int* ndglgd, double* rtlegd);

  Standard_EXPORT static int mmtrpjj_(int*    ncofmx,
                                      int*    ndimen,
                                      int*    ncoeff,
                                      double* epsi3d,
                                      int*    iordre,
                                      double* crvlgd,
                                      double* ycvmax,
                                      double* errmax,
                                      int*    ncfnew);

  Standard_EXPORT static int mmjacan_(const int* ideriv, int* ndeg, double* poljac, double* polcan);

  Standard_EXPORT static int mmveps3_(double* eps03);

  Standard_EXPORT static double pow__di(double* x, int* n);

  Standard_EXPORT static double mzsnorm_(int* ndimen, double* vecteu);
};

#endif
