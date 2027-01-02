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

#include <gtest/gtest.h>

#include <FSD_BinaryFile.hxx>
#include <Standard_Persistent.hxx>
#include <Storage_Data.hxx>
#include <Storage_DefaultCallBack.hxx>
#include <Storage_Schema.hxx>
#include <Storage_StreamWriteError.hxx>
#include <TCollection_AsciiString.hxx>

#include <functional>

namespace
{
//! Storage_Schema with its protected type binding methods made public.
class Storage_SchemaTestSchema : public Storage_Schema
{
public:
  using Storage_Schema::BindType;
  using Storage_Schema::HasTypeBinding;
  using Storage_Schema::TypeBinding;

  DEFINE_STANDARD_RTTI_INLINE(Storage_SchemaTestSchema, Storage_Schema)
};

//! Driver without a file. Write() runs the hook at its first driver call and then stops.
class Storage_SchemaTestDriver : public FSD_BinaryFile
{
public:
  explicit Storage_SchemaTestDriver(const std::function<void()>& theHook);

  ~Storage_SchemaTestDriver() override;

  Storage_Error BeginWriteInfoSection() override;

private:
  std::function<void()> myHook;
};

//==================================================================================================

Storage_SchemaTestDriver::Storage_SchemaTestDriver(const std::function<void()>& theHook)
    : myHook(theHook)
{
  SetOpenMode(Storage_VSWrite);
}

//==================================================================================================

Storage_SchemaTestDriver::~Storage_SchemaTestDriver()
{
  // The base class closes an open driver, and there is no file to close.
  SetOpenMode(Storage_VSNone);
}

//==================================================================================================

Storage_Error Storage_SchemaTestDriver::BeginWriteInfoSection()
{
  myHook();
  throw Storage_StreamWriteError();
}
} // namespace

TEST(Storage_SchemaTest, Write_SecondSchemaWritesDuringWrite_EachSchemaKeepsItsOwnData)
{
  const TCollection_AsciiString    aTypeName("TestType");
  occ::handle<Storage_CallBack>    aCallBack = new Storage_DefaultCallBack;
  occ::handle<Standard_Persistent> aObject   = new Standard_Persistent;
  occ::handle<Storage_Data>        aDataA    = new Storage_Data;
  occ::handle<Storage_Data>        aDataB    = new Storage_Data;

  occ::handle<Storage_SchemaTestSchema> aSchemaA = new Storage_SchemaTestSchema;
  occ::handle<Storage_SchemaTestSchema> aSchemaB = new Storage_SchemaTestSchema;

  bool aHookRan       = false;
  bool aBoundInA      = false;
  bool aBoundInB      = false;
  bool aCallBackIsSet = false;
  bool aToAdd         = false;
  bool aAdded         = false;

  // Runs while both schemas are inside Write().
  occ::handle<Storage_SchemaTestDriver> aDriverB = new Storage_SchemaTestDriver([&]() {
    aHookRan = true;
    aSchemaA->BindType(aTypeName, aCallBack);
    aToAdd         = aSchemaA->PersistentToAdd(aObject);
    aAdded         = aSchemaA->AddPersistent(aObject, aTypeName.ToCString());
    aBoundInA      = aSchemaA->HasTypeBinding(aTypeName);
    aCallBackIsSet = aSchemaA->TypeBinding(aTypeName).get() == aCallBack.get();
    aBoundInB      = aSchemaB->HasTypeBinding(aTypeName);
  });
  // Starts the second Write() inside the first one.
  occ::handle<Storage_SchemaTestDriver> aDriverA =
    new Storage_SchemaTestDriver([&]() { aSchemaB->Write(aDriverB, aDataB); });

  aSchemaA->Write(aDriverA, aDataA);

  ASSERT_TRUE(aHookRan);
  EXPECT_TRUE(aToAdd);
  EXPECT_TRUE(aAdded);
  EXPECT_TRUE(aBoundInA);
  EXPECT_TRUE(aCallBackIsSet);
  EXPECT_FALSE(aBoundInB);
  EXPECT_TRUE(aDataA->IsType(aTypeName));
  EXPECT_FALSE(aDataB->IsType(aTypeName));
}

TEST(Storage_SchemaTest, Write_SchemaCreatedDuringWrite_KeepsCurrentDataOfWritingSchema)
{
  const TCollection_AsciiString    aTypeName("TestType");
  occ::handle<Storage_CallBack>    aCallBack = new Storage_DefaultCallBack;
  occ::handle<Standard_Persistent> aObject   = new Standard_Persistent;
  occ::handle<Storage_Data>        aData     = new Storage_Data;

  occ::handle<Storage_SchemaTestSchema> aSchema = new Storage_SchemaTestSchema;

  bool aHookRan = false;
  bool aBound   = false;
  bool aToAdd   = false;
  bool aAdded   = false;

  // Runs while the schema is inside Write().
  occ::handle<Storage_SchemaTestDriver> aDriver = new Storage_SchemaTestDriver([&]() {
    aHookRan = true;
    // Creating another schema must not change the current data of this one.
    occ::handle<Storage_Schema> aOther = new Storage_Schema;
    aSchema->BindType(aTypeName, aCallBack);
    aToAdd = aSchema->PersistentToAdd(aObject);
    aAdded = aSchema->AddPersistent(aObject, aTypeName.ToCString());
    aBound = aSchema->HasTypeBinding(aTypeName);
  });

  aSchema->Write(aDriver, aData);

  ASSERT_TRUE(aHookRan);
  EXPECT_TRUE(aToAdd);
  EXPECT_TRUE(aAdded);
  EXPECT_TRUE(aBound);
  EXPECT_TRUE(aData->IsType(aTypeName));
}
