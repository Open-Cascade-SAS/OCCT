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

#include <BinMDataStd_BooleanArrayDriver.hxx>
#include <BinMDataStd_BooleanListDriver.hxx>
#include <BinMDataStd_ByteArrayDriver.hxx>
#include <BinMDataStd_ExtStringArrayDriver.hxx>
#include <BinMDataStd_IntegerArrayDriver.hxx>
#include <BinMDataStd_IntegerListDriver.hxx>
#include <BinMDataStd_NamedDataDriver.hxx>
#include <BinMDataStd_RealArrayDriver.hxx>
#include <BinMDataStd_RealListDriver.hxx>
#include <BinObjMgt_Persistent.hxx>
#include <BinObjMgt_RRelocationTable.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <NCollection_IndexedMap.hxx>
#include <Storage_HeaderData.hxx>
#include <TDataStd_BooleanArray.hxx>
#include <TDataStd_BooleanList.hxx>
#include <TDataStd_ByteArray.hxx>
#include <TDataStd_ExtStringArray.hxx>
#include <TDataStd_IntegerArray.hxx>
#include <TDataStd_IntegerList.hxx>
#include <TDataStd_NamedData.hxx>
#include <TDataStd_RealArray.hxx>
#include <TDataStd_RealList.hxx>
#include <TDocStd_FormatVersion.hxx>

#include <gtest/gtest.h>

namespace
{
//! Upper index of the span that the short records declare.
constexpr int THE_UPPER = 1000000;

//==================================================================================================

//! Reads theRecord from theStart into theAttribute with theDriver.
bool readRecord(const occ::handle<BinMDF_ADriver>& theDriver,
                BinObjMgt_Persistent&              theRecord,
                const int                          theStart,
                const occ::handle<TDF_Attribute>&  theAttribute)
{
  const occ::handle<Storage_HeaderData> aHeader = new Storage_HeaderData();
  aHeader->SetStorageVersion(static_cast<int>(TDocStd_FormatVersion_CURRENT));
  BinObjMgt_RRelocationTable aRelocTable;
  aRelocTable.SetHeaderData(aHeader);
  theRecord.SetPosition(theStart);
  return theDriver->Paste(theRecord, theAttribute, aRelocTable);
}

//==================================================================================================

//! Reads a record that declares the indices 1 to THE_UPPER and holds no element.
bool readShortRecord(const occ::handle<BinMDF_ADriver>& theDriver,
                     const occ::handle<TDF_Attribute>&  theAttribute)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int aStart = aRecord.Position();
  aRecord << 1 << THE_UPPER;
  return readRecord(theDriver, aRecord, aStart, theAttribute);
}

//==================================================================================================

//! Stores theSource into a record and reads the record back into theTarget.
bool roundTrip(const occ::handle<BinMDF_ADriver>& theDriver,
               const occ::handle<TDF_Attribute>&  theSource,
               const occ::handle<TDF_Attribute>&  theTarget)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int                                               aStart = aRecord.Position();
  NCollection_IndexedMap<occ::handle<Standard_Transient>> aStored;
  theDriver->Paste(theSource, aRecord, aStored);
  return readRecord(theDriver, aRecord, aStart, theTarget);
}
} // namespace

//==================================================================================================

TEST(BinMDataStdTest, IntegerArrayDriver_SpanLargerThanRecord_LeavesNoArray)
{
  const occ::handle<TDataStd_IntegerArray> anArray = new TDataStd_IntegerArray();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_IntegerArrayDriver(Message::DefaultMessenger()), anArray));
  EXPECT_TRUE(anArray->Array().IsNull());
}

//==================================================================================================

TEST(BinMDataStdTest, RealArrayDriver_SpanLargerThanRecord_LeavesNoArray)
{
  const occ::handle<TDataStd_RealArray> anArray = new TDataStd_RealArray();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_RealArrayDriver(Message::DefaultMessenger()), anArray));
  EXPECT_TRUE(anArray->Array().IsNull());
}

//==================================================================================================

TEST(BinMDataStdTest, ExtStringArrayDriver_SpanLargerThanRecord_LeavesNoArray)
{
  const occ::handle<TDataStd_ExtStringArray> anArray = new TDataStd_ExtStringArray();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_ExtStringArrayDriver(Message::DefaultMessenger()), anArray));
  EXPECT_TRUE(anArray->Array().IsNull());
}

//==================================================================================================

TEST(BinMDataStdTest, ByteArrayDriver_SpanLargerThanRecord_Fails)
{
  const occ::handle<TDataStd_ByteArray> anArray = new TDataStd_ByteArray();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_ByteArrayDriver(Message::DefaultMessenger()), anArray));
  EXPECT_TRUE(anArray->InternalArray().IsNull());
}

//==================================================================================================

TEST(BinMDataStdTest, BooleanArrayDriver_SpanLargerThanRecord_Fails)
{
  const occ::handle<TDataStd_BooleanArray> anArray = new TDataStd_BooleanArray();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_BooleanArrayDriver(Message::DefaultMessenger()), anArray));
  EXPECT_TRUE(anArray->InternalArray().IsNull());
}

//==================================================================================================

TEST(BinMDataStdTest, IntegerListDriver_SpanLargerThanRecord_Fails)
{
  const occ::handle<TDataStd_IntegerList> aList = new TDataStd_IntegerList();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_IntegerListDriver(Message::DefaultMessenger()), aList));
  EXPECT_EQ(aList->Extent(), 0);
}

//==================================================================================================

TEST(BinMDataStdTest, RealListDriver_SpanLargerThanRecord_Fails)
{
  const occ::handle<TDataStd_RealList> aList = new TDataStd_RealList();
  EXPECT_FALSE(readShortRecord(new BinMDataStd_RealListDriver(Message::DefaultMessenger()), aList));
  EXPECT_EQ(aList->Extent(), 0);
}

//==================================================================================================

TEST(BinMDataStdTest, BooleanListDriver_SpanLargerThanRecord_Fails)
{
  const occ::handle<TDataStd_BooleanList> aList = new TDataStd_BooleanList();
  EXPECT_FALSE(
    readShortRecord(new BinMDataStd_BooleanListDriver(Message::DefaultMessenger()), aList));
  EXPECT_EQ(aList->Extent(), 0);
}

//==================================================================================================

TEST(BinMDataStdTest, ArrayDrivers_StoredArray_ReadsBack)
{
  const occ::handle<Message_Messenger> aMessenger = Message::DefaultMessenger();

  const occ::handle<TDataStd_IntegerArray> anInts = new TDataStd_IntegerArray();
  anInts->Init(1, 3);
  anInts->SetValue(3, 7);
  const occ::handle<TDataStd_IntegerArray> anIntsRead = new TDataStd_IntegerArray();
  EXPECT_TRUE(roundTrip(new BinMDataStd_IntegerArrayDriver(aMessenger), anInts, anIntsRead));
  ASSERT_FALSE(anIntsRead->Array().IsNull());
  EXPECT_EQ(anIntsRead->Value(3), 7);

  const occ::handle<TDataStd_RealArray> aReals = new TDataStd_RealArray();
  aReals->Init(1, 3);
  aReals->SetValue(3, 7.5);
  const occ::handle<TDataStd_RealArray> aRealsRead = new TDataStd_RealArray();
  EXPECT_TRUE(roundTrip(new BinMDataStd_RealArrayDriver(aMessenger), aReals, aRealsRead));
  ASSERT_FALSE(aRealsRead->Array().IsNull());
  EXPECT_DOUBLE_EQ(aRealsRead->Value(3), 7.5);

  // Empty strings take the smallest room a string can take in a record.
  const occ::handle<TDataStd_ExtStringArray> aStrings = new TDataStd_ExtStringArray();
  aStrings->Init(1, 40);
  const occ::handle<TDataStd_ExtStringArray> aStringsRead = new TDataStd_ExtStringArray();
  EXPECT_TRUE(roundTrip(new BinMDataStd_ExtStringArrayDriver(aMessenger), aStrings, aStringsRead));
  ASSERT_FALSE(aStringsRead->Array().IsNull());
  EXPECT_EQ(aStringsRead->Upper(), 40);

  const occ::handle<TDataStd_ByteArray> aBytes = new TDataStd_ByteArray();
  aBytes->Init(1, 3);
  aBytes->SetValue(3, 7);
  const occ::handle<TDataStd_ByteArray> aBytesRead = new TDataStd_ByteArray();
  EXPECT_TRUE(roundTrip(new BinMDataStd_ByteArrayDriver(aMessenger), aBytes, aBytesRead));
  ASSERT_FALSE(aBytesRead->InternalArray().IsNull());
  EXPECT_EQ(aBytesRead->Value(3), 7);

  // The bits end the record: the room it holds is exactly the room they need.
  for (const int anUpper : {1, 8, 9})
  {
    SCOPED_TRACE(anUpper);
    const occ::handle<TDataStd_BooleanArray> aBits = new TDataStd_BooleanArray();
    aBits->Init(1, anUpper);
    aBits->SetValue(anUpper, true);
    const occ::handle<TDataStd_BooleanArray> aBitsRead = new TDataStd_BooleanArray();
    EXPECT_TRUE(roundTrip(new BinMDataStd_BooleanArrayDriver(aMessenger), aBits, aBitsRead));
    ASSERT_FALSE(aBitsRead->InternalArray().IsNull());
    EXPECT_TRUE(aBitsRead->Value(anUpper));
  }
}

//==================================================================================================

TEST(BinMDataStdTest, ListDrivers_StoredList_ReadsBack)
{
  const occ::handle<Message_Messenger> aMessenger = Message::DefaultMessenger();

  const occ::handle<TDataStd_IntegerList> anInts = new TDataStd_IntegerList();
  anInts->Append(7);
  const occ::handle<TDataStd_IntegerList> anIntsRead = new TDataStd_IntegerList();
  EXPECT_TRUE(roundTrip(new BinMDataStd_IntegerListDriver(aMessenger), anInts, anIntsRead));
  EXPECT_EQ(anIntsRead->Extent(), 1);

  const occ::handle<TDataStd_RealList> aReals = new TDataStd_RealList();
  aReals->Append(7.5);
  const occ::handle<TDataStd_RealList> aRealsRead = new TDataStd_RealList();
  EXPECT_TRUE(roundTrip(new BinMDataStd_RealListDriver(aMessenger), aReals, aRealsRead));
  EXPECT_EQ(aRealsRead->Extent(), 1);

  const occ::handle<TDataStd_BooleanList> aBools = new TDataStd_BooleanList();
  aBools->Append(true);
  const occ::handle<TDataStd_BooleanList> aBoolsRead = new TDataStd_BooleanList();
  EXPECT_TRUE(roundTrip(new BinMDataStd_BooleanListDriver(aMessenger), aBools, aBoolsRead));
  EXPECT_EQ(aBoolsRead->Extent(), 1);
}

//==================================================================================================

TEST(BinMDataStdTest, NamedDataDriver_StoredArrays_ReadBack)
{
  const occ::handle<NCollection_HArray1<int>> anInts = new NCollection_HArray1<int>(1, 3);
  anInts->Init(7);
  const occ::handle<NCollection_HArray1<double>> aReals = new NCollection_HArray1<double>(1, 3);
  aReals->Init(7.5);
  const occ::handle<TDataStd_NamedData> aData = new TDataStd_NamedData();
  aData->SetArrayOfIntegers("i", anInts);
  aData->SetArrayOfReals("r", aReals);

  const occ::handle<TDataStd_NamedData> aDataRead = new TDataStd_NamedData();
  EXPECT_TRUE(
    roundTrip(new BinMDataStd_NamedDataDriver(Message::DefaultMessenger()), aData, aDataRead));
  ASSERT_TRUE(aDataRead->HasArrayOfReals("r"));
  EXPECT_EQ(aDataRead->GetArrayOfReals("r")->Length(), 3);
}
