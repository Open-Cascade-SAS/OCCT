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

#include <OSD_Environment.hxx>
#include <Resource_Manager.hxx>
#include <TCollection_AsciiString.hxx>

// Test OCC27849: directory names can contain dots, spaces and several path segments.
TEST(Resource_ManagerTest, OCC27849_PathsWithSpecialChars)
{
  for (const char* aDir : {"path",
                           "path.with.dots",
                           "path with spaces",
                           "nested/dirs/path with spaces",
                           "nested.dirs/path.with.dots"})
  {
    OSD_Environment anEnv("CSF_TestResourceDefaults", aDir);
    anEnv.Build();

    TCollection_AsciiString aPath;
    Resource_Manager::GetResourcePath(aPath, "TestResource", false);
    EXPECT_STREQ(aPath.ToCString(), (TCollection_AsciiString(aDir) + "/TestResource").ToCString());

    anEnv.Remove();
  }
}

TEST(Resource_ManagerTest, Save_NoUserDirectory_ReturnsFalse)
{
  Resource_Manager aManager("TestResourceNoDirectory");
  aManager.SetResource("test.key", "test_value");

  EXPECT_STREQ(aManager.Value("test.key"), "test_value");
  EXPECT_FALSE(aManager.Save());
}
