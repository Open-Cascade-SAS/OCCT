// Copyright (c) 2026 OPEN CASCADE SAS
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

#ifndef ChFi3d_ExtremityKind_HeaderFile
#define ChFi3d_ExtremityKind_HeaderFile

//! Kinds of end for the first or last point of a fillet piece, passed as the
//! theFirstEndKind and theLastEndKind arguments of ChFi3d_Builder::ComputeData,
//! PerformSurf and SimulSurf.
//! ComputeData compares them by order: from OnSame up one contact reaching a
//! face boundary is enough to end the walking, from Corner up it does not go
//! on past that boundary, and TangentPlane trims a piece that lies wholly
//! on the extension. On return the value is NotAnEnd when the piece does not
//! reach the end.
enum class ChFi3d_ExtremityKind
{
  NotAnEnd = 0,
  SpineEnd = 1,
  //! Spine end whose status is ChFiDS_OnSame
  OnSame = 2,
  //! Both ends of a piece built by ChFi3d_FilBuilder::PerformThreeCorner
  Corner = 3,
  //! Spine end where ChFiDS_Spine::IsTangencyExtremity() holds
  Tangency = 4,
  //! No face left at the end: ChFi3d_BuildPlane put the tangent plane of the last one in its place
  TangentPlane = 5
};

#endif // ChFi3d_ExtremityKind_HeaderFile
