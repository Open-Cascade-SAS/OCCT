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

#include <BinMFunction_GraphNodeDriver.hxx>
#include <BinMFunction_ScopeDriver.hxx>
#include <BinObjMgt_Persistent.hxx>
#include <BinObjMgt_RRelocationTable.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <NCollection_IndexedMap.hxx>
#include <TDF_Data.hxx>
#include <TDF_Label.hxx>
#include <TFunction_GraphNode.hxx>
#include <TFunction_Scope.hxx>

#include <gtest/gtest.h>

namespace
{
//! Count that the short records declare.
constexpr int THE_COUNT = 1000000;

//==================================================================================================

//! Reads theRecord from theStart into theAttribute with theDriver.
bool readRecord(const occ::handle<BinMDF_ADriver>& theDriver,
                BinObjMgt_Persistent&              theRecord,
                const int                          theStart,
                const occ::handle<TDF_Attribute>&  theAttribute)
{
  BinObjMgt_RRelocationTable aRelocTable;
  theRecord.SetPosition(theStart);
  return theDriver->Paste(theRecord, theAttribute, aRelocTable);
}

//==================================================================================================

//! Reads a graph node record that declares the two counts and holds no function ID.
bool readShortNode(const int                               theNbPrevious,
                   const int                               theNbNext,
                   const occ::handle<TFunction_GraphNode>& theNode)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int aStart = aRecord.Position();
  aRecord << 0 << theNbPrevious << theNbNext;
  return readRecord(new BinMFunction_GraphNodeDriver(Message::DefaultMessenger()),
                    aRecord,
                    aStart,
                    theNode);
}
} // namespace

//==================================================================================================

TEST(BinMFunctionTest, GraphNodeDriver_PreviousCountLargerThanRecord_Fails)
{
  const occ::handle<TFunction_GraphNode> aNode = new TFunction_GraphNode();
  EXPECT_FALSE(readShortNode(THE_COUNT, 0, aNode));
  EXPECT_TRUE(aNode->GetPrevious().IsEmpty());
}

//==================================================================================================

TEST(BinMFunctionTest, GraphNodeDriver_NextCountLargerThanRecord_Fails)
{
  const occ::handle<TFunction_GraphNode> aNode = new TFunction_GraphNode();
  EXPECT_FALSE(readShortNode(0, THE_COUNT, aNode));
  EXPECT_TRUE(aNode->GetNext().IsEmpty());
}

//==================================================================================================

TEST(BinMFunctionTest, ScopeDriver_NegativeCount_Fails)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int aStart = aRecord.Position();
  aRecord << -5;
  const occ::handle<TFunction_Scope> aScope = new TFunction_Scope();
  EXPECT_FALSE(
    readRecord(new BinMFunction_ScopeDriver(Message::DefaultMessenger()), aRecord, aStart, aScope));
}

//==================================================================================================

TEST(BinMFunctionTest, Drivers_StoredAttribute_ReadsBack)
{
  const occ::handle<Message_Messenger>                    aMessenger = Message::DefaultMessenger();
  NCollection_IndexedMap<occ::handle<Standard_Transient>> aStored;

  const occ::handle<TFunction_GraphNode> aNode = new TFunction_GraphNode();
  aNode->AddPrevious(1);
  aNode->AddNext(2);
  const occ::handle<BinMDF_ADriver> aNodeDriver = new BinMFunction_GraphNodeDriver(aMessenger);
  BinObjMgt_Persistent              aNodeRecord;
  aNodeRecord.Init();
  const int aNodeStart = aNodeRecord.Position();
  aNodeDriver->Paste(aNode, aNodeRecord, aStored);
  const occ::handle<TFunction_GraphNode> aNodeRead = new TFunction_GraphNode();
  EXPECT_TRUE(readRecord(aNodeDriver, aNodeRecord, aNodeStart, aNodeRead));
  EXPECT_EQ(aNodeRead->GetNext().Extent(), 1);

  // A scope is read into a label, where the entries of its functions are resolved.
  const occ::handle<TDF_Data>        aData  = new TDF_Data();
  const occ::handle<TFunction_Scope> aScope = new TFunction_Scope();
  aData->Root().AddAttribute(aScope);
  aScope->ChangeFunctions().Bind(7, aData->Root().FindChild(1));
  const occ::handle<BinMDF_ADriver> aScopeDriver = new BinMFunction_ScopeDriver(aMessenger);
  BinObjMgt_Persistent              aScopeRecord;
  aScopeRecord.Init();
  const int aScopeStart = aScopeRecord.Position();
  aScopeDriver->Paste(aScope, aScopeRecord, aStored);
  const occ::handle<TDF_Data>        aDataRead  = new TDF_Data();
  const occ::handle<TFunction_Scope> aScopeRead = new TFunction_Scope();
  aDataRead->Root().AddAttribute(aScopeRead);
  EXPECT_TRUE(readRecord(aScopeDriver, aScopeRecord, aScopeStart, aScopeRead));
  EXPECT_EQ(aScopeRead->GetFunctions().Extent(), 1);
}
