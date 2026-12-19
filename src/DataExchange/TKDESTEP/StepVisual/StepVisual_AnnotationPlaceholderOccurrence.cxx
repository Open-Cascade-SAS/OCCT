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

#include <StepVisual_AnnotationPlaceholderOccurrence.hxx>

#include <StepShape_GeometricSet.hxx>

IMPLEMENT_STANDARD_RTTIEXT(StepVisual_AnnotationPlaceholderOccurrence,
                           StepVisual_AnnotationOccurrence)

//==================================================================================================

StepVisual_AnnotationPlaceholderOccurrence::StepVisual_AnnotationPlaceholderOccurrence() = default;

//==================================================================================================

void StepVisual_AnnotationPlaceholderOccurrence::Init(
  const occ::handle<TCollection_HAsciiString>& theName,
  const occ::handle<NCollection_HArray1<occ::handle<StepVisual_PresentationStyleAssignment>>>&
                                             theStyles,
  const occ::handle<StepShape_GeometricSet>& theItem,
  const RoleType                             theRole,
  const double                               theLineSpacing)
{
  StepVisual_AnnotationOccurrence::Init(theName, theStyles, theItem);
  myRole        = theRole;
  myLineSpacing = theLineSpacing;
}
