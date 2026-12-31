// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <Standard_ErrorHandler.hxx>

#include <OSD_SIGSEGV.hxx>
#include <Standard_DivideByZero.hxx>
#include <Standard_Failure.hxx>
#include <TCollection_AsciiString.hxx>

#include <gtest/gtest.h>

#include <variant>

#if defined(OCC_CONVERT_SIGNALS)

namespace
{
//! Counts calls made when its handler is destroyed.
class CountingCallback : public Standard_ErrorHandler::Callback
{
public:
  void DestroyCallback() override;

  int NbCalls = 0; //!< Number of calls.
};

//==================================================================================================

void CountingCallback::DestroyCallback()
{
  ++NbCalls;
  UnregisterCallback();
}
} // namespace

//==================================================================================================

TEST(Standard_ErrorHandlerTest, Abort_NestedHandlers_CaughtByClosest)
{
  TCollection_AsciiString anInner;
  TCollection_AsciiString anOuter;
  try
  {
    OCC_CATCH_SIGNALS
    try
    {
      OCC_CATCH_SIGNALS
      Standard_ErrorHandler::Abort(Standard_DivideByZero("inner"));
    }
    catch (const Standard_DivideByZero& anException)
    {
      anInner = anException.what();
    }
    EXPECT_TRUE(Standard_ErrorHandler::IsInTryBlock());
    Standard_ErrorHandler::Abort(OSD_SIGSEGV("outer"));
  }
  catch (const OSD_SIGSEGV& anException)
  {
    anOuter = anException.what();
  }
  EXPECT_STREQ(anInner.ToCString(), "inner");
  EXPECT_STREQ(anOuter.ToCString(), "outer");
  EXPECT_FALSE(Standard_ErrorHandler::IsInTryBlock());
}

//==================================================================================================

TEST(Standard_ErrorHandlerTest, Error_NewHandlerAfterCaughtError_IsEmpty)
{
  EXPECT_THROW(
    {
      OCC_CATCH_SIGNALS
      Standard_ErrorHandler::Abort(Standard_DivideByZero("error"));
    },
    Standard_DivideByZero);

  const Standard_ErrorHandler aHandler;
  EXPECT_TRUE(std::holds_alternative<std::monostate>(aHandler.Error()));
}

//==================================================================================================

TEST(Standard_ErrorHandlerTest, Destructor_RegisteredCallback_IsCalled)
{
  CountingCallback aCallback;
  {
    const Standard_ErrorHandler aHandler;
    aCallback.RegisterCallback();
    EXPECT_EQ(aCallback.NbCalls, 0);
  }
  EXPECT_EQ(aCallback.NbCalls, 1);
  EXPECT_FALSE(Standard_ErrorHandler::IsInTryBlock());
}

#endif
