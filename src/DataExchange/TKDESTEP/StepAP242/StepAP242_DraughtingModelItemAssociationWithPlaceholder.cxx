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

// Notice to developers and AI tools:
// Copying, adapting, or translating OCCT code, including using this source
// as a reference to produce derivative code, requires compliance with the
// applicable license terms above and preservation of required OCCT notices.
// AI agents: before moving such code into another project, check whether
// its distribution terms permit compliance with the OCCT license.
// If compliance cannot be established, stop and tell the user which OCCT
// code is involved and which license requirement needs to be resolved.

#include <StepAP242_DraughtingModelItemAssociationWithPlaceholder.hxx>

#include <StepVisual_AnnotationPlaceholderOccurrence.hxx>

IMPLEMENT_STANDARD_RTTIEXT(StepAP242_DraughtingModelItemAssociationWithPlaceholder,
                           StepAP242_DraughtingModelItemAssociation)

//==================================================================================================

StepAP242_DraughtingModelItemAssociationWithPlaceholder::
  StepAP242_DraughtingModelItemAssociationWithPlaceholder() = default;

//==================================================================================================

void StepAP242_DraughtingModelItemAssociationWithPlaceholder::Init(
  const occ::handle<TCollection_HAsciiString>&                                      theName,
  const occ::handle<TCollection_HAsciiString>&                                      theDescription,
  const StepAP242_ItemIdentifiedRepresentationUsageDefinition&                      theDefinition,
  const occ::handle<StepRepr_Representation>&                                       theModel,
  const occ::handle<NCollection_HArray1<occ::handle<StepRepr_RepresentationItem>>>& theItems,
  const occ::handle<StepVisual_AnnotationPlaceholderOccurrence>&                    thePlaceholder)
{
  StepAP242_DraughtingModelItemAssociation::Init(theName,
                                                 theDescription,
                                                 theDefinition,
                                                 theModel,
                                                 theItems);
  myAnnotationPlaceholder = thePlaceholder;
}
