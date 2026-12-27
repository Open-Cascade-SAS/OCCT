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

#include <DE_ConfigurationContext.hxx>
#include <DE_ConfigurationNode.hxx>
#include <DE_Wrapper.hxx>
#include <DESTEP_ConfigurationNode.hxx>
#include <OSD_File.hxx>
#include <OSD_Path.hxx>
#include <OSD_Protection.hxx>
#include <NCollection_List.hxx>
#include <TCollection_AsciiString.hxx>
#include <TopAbs_ShapeEnum.hxx>

#include <gtest/gtest.h>

namespace
{
class DE_FailedLoadNode : public DESTEP_ConfigurationNode
{
public:
  bool Load(const occ::handle<DE_ConfigurationContext>&) override;
};

//==================================================================================================

bool DE_FailedLoadNode::Load(const occ::handle<DE_ConfigurationContext>&)
{
  return false;
}

// STEP test node with a selectable vendor.
class TestConfigurationNode : public DESTEP_ConfigurationNode
{
public:
  TestConfigurationNode(const char* theVendor);
  TCollection_AsciiString           GetVendor() const override;
  occ::handle<DE_ConfigurationNode> Copy() const override;

private:
  TCollection_AsciiString myVendor; // Test vendor name.
};

//==================================================================================================

TestConfigurationNode::TestConfigurationNode(const char* theVendor)
    : myVendor(theVendor)
{
}

//==================================================================================================

TCollection_AsciiString TestConfigurationNode::GetVendor() const
{
  return myVendor;
}

//==================================================================================================

occ::handle<DE_ConfigurationNode> TestConfigurationNode::Copy() const
{
  return new TestConfigurationNode(*this);
}

// Each file test owns a temporary resource and removes it after use.
class DE_ConfigurationFileTest : public testing::Test
{
protected:
  void SetUp() override;
  void TearDown() override;
  void WriteResource(const TCollection_AsciiString& theResource);

  OSD_File                myFile;     // Temporary resource file.
  TCollection_AsciiString myFileName; // Temporary resource path.
};

//==================================================================================================

void DE_ConfigurationFileTest::SetUp()
{
  myFile.BuildTemporary();
  ASSERT_FALSE(myFile.Failed());
  ASSERT_TRUE(myFile.IsOpen());
  OSD_Path aPath;
  myFile.Path(aPath);
  aPath.SystemName(myFileName);
  myFile.Close();
  ASSERT_FALSE(myFile.Failed());
}

//==================================================================================================

void DE_ConfigurationFileTest::TearDown()
{
  if (myFile.IsOpen())
  {
    myFile.Close();
  }
  if (!myFileName.IsEmpty() && myFile.Exists())
  {
    myFile.Remove();
    EXPECT_FALSE(myFile.Failed());
  }
}

//==================================================================================================

void DE_ConfigurationFileTest::WriteResource(const TCollection_AsciiString& theResource)
{
  myFile.Open(OSD_ReadWrite, OSD_Protection());
  ASSERT_FALSE(myFile.Failed());
  myFile.Write(theResource, theResource.Length());
  ASSERT_FALSE(myFile.Failed());
  myFile.Close();
  ASSERT_FALSE(myFile.Failed());
}
} // namespace

TEST(DE_ConfigurationContextTest, BlankAndCommentLines)
{
  DE_ConfigurationContext aContext;
  ASSERT_TRUE(aContext.LoadStr("\n  \t\r\n ! comment\n first : one\n\t\nsecond: two\n"));
  EXPECT_EQ(aContext.StringVal("first", ""), "one");
  EXPECT_EQ(aContext.StringVal("second", ""), "two");
  EXPECT_EQ(aContext.GetInternalMap().Size(), size_t(2));
}

//==================================================================================================

TEST(DE_ConfigurationContextTest, SyntaxFailure)
{
  DE_ConfigurationContext aContext;
  for (const char* aText : {"no separator", ":", " : value", "first: one\ninvalid\n"})
  {
    EXPECT_FALSE(aContext.LoadStr(aText));
  }
  ASSERT_TRUE(aContext.LoadStr("empty:\nescaped: \\ value\n"));
  EXPECT_TRUE(aContext.StringVal("empty", "").IsEmpty());
  EXPECT_EQ(aContext.StringVal("escaped", ""), " value");
}

//==================================================================================================

TEST(DE_ConfigurationContextTest, MissingFileDoesNotLoadDefaults)
{
  OSD_File aFile;
  aFile.BuildTemporary();
  ASSERT_FALSE(aFile.Failed());
  OSD_Path aPath;
  aFile.Path(aPath);
  TCollection_AsciiString aName;
  aPath.SystemName(aName);
  aFile.Close();
  aFile.Remove();
  ASSERT_FALSE(aFile.Exists());

  DE_ConfigurationContext aContext;
  EXPECT_FALSE(aContext.LoadFile(aName));
  DESTEP_ConfigurationNode aNode;
  aNode.GlobalParameters.LengthUnit = 25.4;
  DE_ConfigurationNode& aBase       = aNode;
  EXPECT_FALSE(aBase.Load(aName));
  EXPECT_EQ(aNode.GlobalParameters.LengthUnit, 25.4);
}

//==================================================================================================

TEST(DE_WrapperTest, HandleCopyPreservesSourceFlag)
{
  const occ::handle<DE_Wrapper> aSource = new DE_Wrapper;
  for (const bool aKeep : {false, true})
  {
    aSource->SetKeepUpdates(aKeep);
    const DE_Wrapper aCopy(aSource);
    EXPECT_EQ(aSource->KeepUpdates(), aKeep);
    EXPECT_EQ(aCopy.KeepUpdates(), aKeep);
  }
}

//==================================================================================================

TEST(DE_WrapperTest, PropagatesLoadFailures)
{
  DE_Wrapper aWrapper;
  EXPECT_FALSE(aWrapper.Load("invalid configuration"));
  const occ::handle<DE_ConfigurationContext> aContext = new DE_ConfigurationContext;
  ASSERT_TRUE(aWrapper.Bind(new DE_FailedLoadNode));
  EXPECT_FALSE(aWrapper.Load(aContext));
  EXPECT_TRUE(aWrapper.Load(aContext, false));
}

//==================================================================================================

TEST(DE_WrapperTest, DisabledVendorSurvivesRoundTrip)
{
  DE_Wrapper                                  aSource;
  const occ::handle<DESTEP_ConfigurationNode> aNode = new DESTEP_ConfigurationNode;
  ASSERT_TRUE(aSource.Bind(aNode));
  aNode->SetEnabled(false);
  const TCollection_AsciiString               aSaved = aSource.Save();
  DE_Wrapper                                  aTarget;
  const occ::handle<DESTEP_ConfigurationNode> aRestored = new DESTEP_ConfigurationNode;
  ASSERT_TRUE(aTarget.Bind(aRestored));
  ASSERT_TRUE(aTarget.Load(aSaved));
  EXPECT_FALSE(aRestored->IsEnabled());
}

//==================================================================================================

TEST(DE_ShapeFixConfigurationNodeTest, FractionalLimitsAndTopologyRoundTrip)
{
  const occ::handle<DE_ConfigurationContext> aContext = new DE_ConfigurationContext;
  ASSERT_TRUE(aContext->LoadStr("provider.STEP.OCC.healing.max.tail.width : 0.125\n"
                                "provider.STEP.OCC.healing.max.tail.angle : 12.5\n"
                                "provider.STEP.OCC.healing.detalization.level : 6\n"
                                "provider.STEP.OCC.healing.non.manifold : 1\n"));
  DESTEP_ConfigurationNode aNode;
  ASSERT_TRUE(aNode.Load(aContext));
  EXPECT_EQ(aNode.ShapeFixParameters.MaxTailWidth, 0.125);
  EXPECT_EQ(aNode.ShapeFixParameters.MaxTailAngle, 12.5);
  EXPECT_EQ(aNode.ShapeFixParameters.DetalizationLevel, TopAbs_EDGE);
  EXPECT_TRUE(aNode.ShapeFixParameters.NonManifold);
  ASSERT_TRUE(aContext->LoadStr(aNode.Save()));
  DESTEP_ConfigurationNode aRestored;
  ASSERT_TRUE(aRestored.Load(aContext));
  EXPECT_EQ(aRestored.ShapeFixParameters.MaxTailWidth, 0.125);
  EXPECT_EQ(aRestored.ShapeFixParameters.MaxTailAngle, 12.5);
  EXPECT_EQ(aRestored.ShapeFixParameters.DetalizationLevel, TopAbs_EDGE);
  EXPECT_TRUE(aRestored.ShapeFixParameters.NonManifold);

  DESTEP_ConfigurationNode aDefaults;
  EXPECT_EQ(aDefaults.ShapeFixParameters.MaxTailAngle, 0.0);
  EXPECT_EQ(aDefaults.ShapeFixParameters.MaxTailWidth, -1.0);
}

//==================================================================================================

TEST(DE_WrapperTest, Copy_IsolatesProviderSettingsAndPreservesPriority)
{
  occ::handle<DE_Wrapper>               aSource = new DE_Wrapper();
  occ::handle<DESTEP_ConfigurationNode> aStep   = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aSource->Bind(aStep));
  ASSERT_TRUE(aSource->Bind(new TestConfigurationNode("Other")));
  NCollection_List<TCollection_AsciiString> aPriority;
  aPriority.Append("Other");
  aSource->ChangePriority("STEP", aPriority, true);
  aSource->GlobalParameters.LengthUnit = 25.4;
  aSource->GlobalParameters.SystemUnit = 1000.0;
  aSource->SetKeepUpdates(true);
  aStep->GlobalParameters.LengthUnit = 10.0;

  occ::handle<DE_Wrapper> aCopy = aSource->Copy();
  ASSERT_FALSE(aCopy.IsNull());
  occ::handle<DE_ConfigurationNode> aCopiedNode;
  ASSERT_TRUE(aCopy->Find("STEP", "OCC", aCopiedNode));
  occ::handle<DESTEP_ConfigurationNode> aCopiedStep =
    occ::down_cast<DESTEP_ConfigurationNode>(aCopiedNode);
  ASSERT_FALSE(aCopiedStep.IsNull());
  EXPECT_NE(aCopiedStep.get(), aStep.get());
  EXPECT_EQ(aCopy->GlobalParameters.LengthUnit, 25.4);
  EXPECT_EQ(aCopy->GlobalParameters.SystemUnit, 1000.0);
  EXPECT_EQ(aCopiedStep->GlobalParameters.LengthUnit, 10.0);
  EXPECT_TRUE(aCopy->KeepUpdates());
  EXPECT_FALSE(aCopiedStep->IsEnabled());
  EXPECT_EQ(aCopy->Nodes().Find("STEP").FindKey(1), "Other");

  aCopiedStep->InternalParameters.ReadColor = false;
  aCopiedStep->GlobalParameters.LengthUnit  = 1.0;
  aCopiedStep->SetEnabled(true);
  EXPECT_TRUE(aStep->InternalParameters.ReadColor);
  EXPECT_EQ(aStep->GlobalParameters.LengthUnit, 10.0);
  EXPECT_FALSE(aStep->IsEnabled());
  occ::handle<DE_ConfigurationNode> aSourceOther;
  occ::handle<DE_ConfigurationNode> aCopiedOther;
  ASSERT_TRUE(aSource->Find("STEP", "Other", aSourceOther));
  ASSERT_TRUE(aCopy->Find("STEP", "Other", aCopiedOther));
  aSourceOther->SetEnabled(false);
  EXPECT_TRUE(aCopiedOther->IsEnabled());
}

//==================================================================================================

TEST(DE_WrapperTest, HandleConstructor_IsolatesNodesWithoutChangingSource)
{
  occ::handle<DE_Wrapper>               aSource = new DE_Wrapper();
  occ::handle<DESTEP_ConfigurationNode> aStep   = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aSource->Bind(aStep));
  aSource->SetKeepUpdates(true);
  aSource->GlobalParameters.LengthUnit = 25.4;
  aStep->SetEnabled(false);

  DE_Wrapper aCopy(aSource);
  EXPECT_TRUE(aSource->KeepUpdates());
  EXPECT_TRUE(aCopy.KeepUpdates());
  EXPECT_EQ(aCopy.GlobalParameters.LengthUnit, 25.4);
  occ::handle<DE_ConfigurationNode> aCopiedNode;
  ASSERT_TRUE(aCopy.Find("STEP", "OCC", aCopiedNode));
  EXPECT_NE(aCopiedNode.get(), aStep.get());
  EXPECT_FALSE(aCopiedNode->IsEnabled());
  aCopiedNode->SetEnabled(true);
  EXPECT_FALSE(aStep->IsEnabled());
}

//==================================================================================================

TEST(DE_WrapperTest, HandleConstructor_NullSourceCreatesDefaultWrapper)
{
  DE_Wrapper aWrapper{occ::handle<DE_Wrapper>()};
  EXPECT_TRUE(aWrapper.Nodes().IsEmpty());
  EXPECT_FALSE(aWrapper.KeepUpdates());
  EXPECT_EQ(aWrapper.GlobalParameters.LengthUnit, 1.0);
  EXPECT_EQ(aWrapper.GlobalParameters.SystemUnit, 1.0);
}

//==================================================================================================

TEST(DE_WrapperTest, ReferenceConstructor_IsolatesNodes)
{
  DE_Wrapper                            aSource;
  occ::handle<DESTEP_ConfigurationNode> aStep = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aSource.Bind(aStep));
  aSource.SetKeepUpdates(true);
  DE_Wrapper                        aCopy(aSource);
  occ::handle<DE_ConfigurationNode> aCopiedNode;
  ASSERT_TRUE(aCopy.Find("STEP", "OCC", aCopiedNode));
  EXPECT_NE(aCopiedNode.get(), aStep.get());
  EXPECT_TRUE(aCopy.KeepUpdates());
  aCopiedNode->SetEnabled(false);
  EXPECT_TRUE(aStep->IsEnabled());
}

//==================================================================================================

TEST(DE_WrapperTest, Assignment_ReplacesConfigurationWithIndependentNodes)
{
  DE_Wrapper                            aSource;
  occ::handle<DESTEP_ConfigurationNode> aStep = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aSource.Bind(aStep));
  aSource.SetKeepUpdates(true);
  aSource.GlobalParameters.SystemUnit = 1000.0;
  DE_Wrapper aCopy;
  ASSERT_TRUE(aCopy.Bind(new TestConfigurationNode("Other")));
  aCopy = aSource;
  occ::handle<DE_ConfigurationNode> aCopiedNode;
  ASSERT_TRUE(aCopy.Find("STEP", "OCC", aCopiedNode));
  EXPECT_FALSE(aCopy.Find("STEP", "Other", aCopiedNode));
  ASSERT_TRUE(aCopy.Find("STEP", "OCC", aCopiedNode));
  EXPECT_NE(aCopiedNode.get(), aStep.get());
  EXPECT_TRUE(aCopy.KeepUpdates());
  EXPECT_EQ(aCopy.GlobalParameters.SystemUnit, 1000.0);
  aCopiedNode->SetEnabled(false);
  EXPECT_TRUE(aStep->IsEnabled());
  DE_Wrapper& aSelf = aCopy;
  aCopy             = aSelf;
  occ::handle<DE_ConfigurationNode> aAfterSelfAssignment;
  ASSERT_TRUE(aCopy.Find("STEP", "OCC", aAfterSelfAssignment));
  EXPECT_EQ(aAfterSelfAssignment, aCopiedNode);
}

//==================================================================================================

TEST(DE_WrapperTest, Load_MalformedStringLeavesConfigurationUnchanged)
{
  DE_Wrapper aWrapper;
  ASSERT_TRUE(aWrapper.Bind(new DESTEP_ConfigurationNode()));
  const TCollection_AsciiString aBefore = aWrapper.Save();
  const TCollection_AsciiString aMalformed(
    "global.general.length.unit:25.4\nprovider.STEP.OCC.read.color:0\ninvalid line");
  EXPECT_FALSE(aWrapper.Load(aMalformed));
  EXPECT_EQ(aWrapper.Save(), aBefore);
  EXPECT_FALSE(aWrapper.Load(aMalformed, false));
  EXPECT_EQ(aWrapper.Save(), aBefore);
}

//==================================================================================================

TEST(DE_ConfigurationContextTest, LoadStr_ReportsInvalidLines)
{
  DE_ConfigurationContext aContext;
  EXPECT_FALSE(aContext.LoadStr("invalid line"));
  EXPECT_FALSE(aContext.LoadStr(":value"));
  EXPECT_FALSE(aContext.LoadStr("global.general.length.unit:25.4\ninvalid line"));
}

//==================================================================================================

TEST(DE_ConfigurationContextTest, LoadStr_AcceptsEmptyLinesCommentsAndEmptyValues)
{
  DE_ConfigurationContext aContext;
  EXPECT_TRUE(aContext.LoadStr(""));
  EXPECT_TRUE(aContext.LoadStr(" \t\r\n\n! Comment\n \t! Indented comment\n"));
  ASSERT_TRUE(aContext.LoadStr(" \tkey : value \t\nempty:\n"));
  EXPECT_EQ(aContext.StringVal("key", "missing"), "value");
  EXPECT_TRUE(aContext.IsParamSet("empty"));
  EXPECT_TRUE(aContext.StringVal("empty", "missing").IsEmpty());
}

//==================================================================================================

TEST_F(DE_ConfigurationFileTest, Load_MissingFileReportsFailure)
{
  myFile.Remove();
  ASSERT_FALSE(myFile.Failed());
  ASSERT_FALSE(myFile.Exists());
  DE_ConfigurationContext aContext;
  EXPECT_FALSE(aContext.LoadFile(myFileName));
}

//==================================================================================================

TEST_F(DE_ConfigurationFileTest, Load_MalformedFileLeavesSettingsUnchanged)
{
  WriteResource("global.general.length.unit:25.4\nprovider.STEP.OCC.read.color:0\ninvalid line\n");
  ASSERT_FALSE(HasFatalFailure());
  DE_Wrapper                        aWrapper;
  occ::handle<DE_ConfigurationNode> aNode = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aWrapper.Bind(aNode));
  const TCollection_AsciiString aBefore = aWrapper.Save();

  EXPECT_FALSE(aNode->Load(myFileName));
  EXPECT_EQ(aWrapper.Save(), aBefore);
  EXPECT_FALSE(aWrapper.Load(myFileName));
  EXPECT_EQ(aWrapper.Save(), aBefore);
}

//==================================================================================================

TEST_F(DE_ConfigurationFileTest, Load_ValidFileUpdatesNodeAndWrapper)
{
  WriteResource("global.general.length.unit:25.4\nprovider.STEP.OCC.read.color:0\n");
  ASSERT_FALSE(HasFatalFailure());
  DE_Wrapper                            aWrapper;
  occ::handle<DESTEP_ConfigurationNode> aStep = new DESTEP_ConfigurationNode();
  occ::handle<DE_ConfigurationNode>     aNode = aStep;
  ASSERT_TRUE(aWrapper.Bind(aNode));
  EXPECT_TRUE(aNode->Load(myFileName));
  EXPECT_FALSE(aStep->InternalParameters.ReadColor);
  aStep->InternalParameters.ReadColor = true;

  EXPECT_TRUE(aWrapper.Load(myFileName));
  EXPECT_FALSE(aStep->InternalParameters.ReadColor);
  EXPECT_EQ(aWrapper.GlobalParameters.LengthUnit, 25.4);
}

//==================================================================================================

TEST(DE_WrapperTest, DisabledProviderRoundTrip)
{
  DE_Wrapper                            aSource;
  occ::handle<DESTEP_ConfigurationNode> aOriginal = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aSource.Bind(aOriginal));
  aOriginal->SetEnabled(false);
  DE_Wrapper                            aRestored;
  occ::handle<DESTEP_ConfigurationNode> aNode = new DESTEP_ConfigurationNode();
  ASSERT_TRUE(aRestored.Bind(aNode));
  ASSERT_TRUE(aRestored.Load(aSource.Save()));
  EXPECT_FALSE(aNode->IsEnabled());
}

//==================================================================================================

TEST(DE_WrapperTest, FractionalHealingLimits)
{
  DESTEP_ConfigurationNode             aNode;
  occ::handle<DE_ConfigurationContext> aContext = new DE_ConfigurationContext();
  ASSERT_TRUE(aContext->LoadStr(
    "provider.STEP.OCC.healing.max.tail.angle:2.5\nprovider.STEP.OCC.healing.max.tail.width:0.25"));
  ASSERT_TRUE(aNode.Load(aContext));
  EXPECT_EQ(static_cast<double>(aNode.ShapeFixParameters.MaxTailAngle), 2.5);
  EXPECT_EQ(static_cast<double>(aNode.ShapeFixParameters.MaxTailWidth), 0.25);
}

//==================================================================================================

TEST(DE_WrapperTest, AdditionalHealingFieldsRoundTrip)
{
  DESTEP_ConfigurationNode aSource;
  aSource.ShapeFixParameters.NonManifold        = true;
  aSource.ShapeFixParameters.DetalizationLevel  = TopAbs_FACE;
  occ::handle<DE_ConfigurationContext> aContext = new DE_ConfigurationContext();
  ASSERT_TRUE(aContext->LoadStr(aSource.Save()));
  DESTEP_ConfigurationNode aRestored;
  ASSERT_TRUE(aRestored.Load(aContext));
  EXPECT_TRUE(aRestored.ShapeFixParameters.NonManifold);
  EXPECT_EQ(aRestored.ShapeFixParameters.DetalizationLevel, TopAbs_FACE);
}
