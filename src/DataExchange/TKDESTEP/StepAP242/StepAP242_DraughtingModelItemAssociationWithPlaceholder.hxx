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

#ifndef _StepAP242_DraughtingModelItemAssociationWithPlaceholder_HeaderFile
#define _StepAP242_DraughtingModelItemAssociationWithPlaceholder_HeaderFile

#include <StepAP242_DraughtingModelItemAssociation.hxx>
#include <Standard_Type.hxx>

class StepVisual_AnnotationPlaceholderOccurrence;

//! Links semantic PMI to a draughting callout or annotation occurrence and to
//! the placeholder occurrence that defines its text placement in AP242.
class StepAP242_DraughtingModelItemAssociationWithPlaceholder
    : public StepAP242_DraughtingModelItemAssociation
{
public:
  //! Creates an empty association for the STEP reader.
  Standard_EXPORT StepAP242_DraughtingModelItemAssociationWithPlaceholder();

  //! Initializes the inherited fields, resets IdentifiedItemType to Automatic
  //! and retains the placeholder.
  //! @param[in] theName association name
  //! @param[in] theDescription optional description
  //! @param[in] theDefinition semantic PMI definition
  //! @param[in] theModel draughting model containing the identified item
  //! @param[in] theItems identified items; AP242 expects one callout or annotation occurrence
  //! @param[in] thePlaceholder annotation occurrence with the placement geometry
  Standard_EXPORT void Init(
    const occ::handle<TCollection_HAsciiString>&                 theName,
    const occ::handle<TCollection_HAsciiString>&                 theDescription,
    const StepAP242_ItemIdentifiedRepresentationUsageDefinition& theDefinition,
    const occ::handle<StepRepr_Representation>&                  theModel,
    const occ::handle<NCollection_HArray1<occ::handle<StepRepr_RepresentationItem>>>& theItems,
    const occ::handle<StepVisual_AnnotationPlaceholderOccurrence>& thePlaceholder);

  //! @return The shared placeholder occurrence, or null before initialization.
  const occ::handle<StepVisual_AnnotationPlaceholderOccurrence>& AnnotationPlaceholder() const
  {
    return myAnnotationPlaceholder;
  }

  //! @param[in] thePlaceholder shared occurrence defining the text placement
  void SetAnnotationPlaceholder(
    const occ::handle<StepVisual_AnnotationPlaceholderOccurrence>& thePlaceholder)
  {
    myAnnotationPlaceholder = thePlaceholder;
  }

  DEFINE_STANDARD_RTTIEXT(StepAP242_DraughtingModelItemAssociationWithPlaceholder,
                          StepAP242_DraughtingModelItemAssociation)

private:
  occ::handle<StepVisual_AnnotationPlaceholderOccurrence>
    myAnnotationPlaceholder; //!< AP242 text placement.
};

#endif // _StepAP242_DraughtingModelItemAssociationWithPlaceholder_HeaderFile
