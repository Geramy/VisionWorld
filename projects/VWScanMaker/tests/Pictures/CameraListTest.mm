#include <VWScanMaker/Pictures/CameraList.hpp>

#include "TestFolder.hpp"

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

std::map<std::string, avatar::Vector3> read(NSString* text) {
    const TestFolder folder;
    [text writeToURL:folder.file(@"cameras.json") atomically:NO encoding:NSUTF8StringEncoding error:nil];
    return read_camera_list(folder.url());
}

TEST(CameraListTest, ReadsWhatThePhoneWrote) {
    const auto places = read(@"{\"format\":1,\"cameras\":[{\"file\":\"0001.heic\",\"seconds\":12.5,"
                             @"\"position\":[1,2.5,-3],\"turn\":[0,0,0,1]}]}");
    ASSERT_EQ(places.size(), 1U);
    EXPECT_EQ(places.at("0001.heic"), (avatar::Vector3{1.0F, 2.5F, -3.0F}));
}

TEST(CameraListTest, LeavesOutWhatMakesNoSense) {
    EXPECT_TRUE(read(@"").empty());
    EXPECT_TRUE(read(@"[]").empty());
    EXPECT_TRUE(read(@"{\"format\":2,\"cameras\":[{\"file\":\"a\",\"position\":[1,2,3]}]}").empty());
    EXPECT_TRUE(read(@"{\"format\":1,\"cameras\":7}").empty());
    EXPECT_TRUE(read(@"{\"format\":1,\"cameras\":[3,{\"file\":5,\"position\":[1,2,3]},{\"file\":\"a\",\"position\":[1,2]}]}").empty());
    EXPECT_TRUE(read(@"{\"format\":1,\"cameras\":[{\"file\":\"a\",\"position\":[1,1e300,3]}]}").empty());
    EXPECT_TRUE(read(@"{\"format\":1,\"cameras\":[{\"file\":\"a\",\"position\":[1,\"x\",3]}]}").empty());
}

}  // namespace
}  // namespace vw::scan
