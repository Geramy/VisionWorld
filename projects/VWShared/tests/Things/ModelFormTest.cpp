#include <VWShared/Things/ImportLimits.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Things/ThingForm.hpp>

#include <gtest/gtest.h>

namespace vw::things {
namespace {

ModelForm bench() {
    ModelForm model{.bytes = 5'000, .triangles = 12, .made = {1'500, 3, 600}};
    model.file.fill(7);
    return model;
}

TEST(ModelFormTest, IsNeverStretched) {
    EXPECT_EQ(bench().scaled_to(3'000), (ThingSize{3'000, ThingSize::kSmallest, 1'200}));
    EXPECT_EQ(bench().scaled_to(1).x, ThingSize::kSmallest);
    EXPECT_EQ(bench().scaled_to(1'000'000).x, ThingSize::kLargest);
    ThingForm form{.size = bench().scaled_to(3'000), .model = bench()};
    EXPECT_TRUE(form.is_valid());
    EXPECT_EQ(form.triangles(), 12U);
    EXPECT_EQ(fitted(form, {10, 10, 600}), bench().scaled_to(600));
    form.size.z += 1;
    EXPECT_FALSE(form.is_valid());
    EXPECT_FALSE((ThingForm{.shape = Shape::Ball, .size = ThingSize::cube(100), .model = bench()}.is_valid()));
}

TEST(ModelFormTest, KnowsWhatCannotBe) {
    const auto with = [](auto change) {
        auto model = bench();
        change(model);
        return model.is_valid();
    };
    EXPECT_TRUE(bench().is_valid());
    EXPECT_FALSE(with([](auto& model) { model.file = {}; }));
    EXPECT_FALSE(with([](auto& model) { model.bytes = ImportLimits::kShapeBytes + 1; }));
    EXPECT_FALSE(with([](auto& model) { model.triangles = 0; }));
    EXPECT_FALSE(with([](auto& model) { model.made = {0, 0, 0}; }));
    EXPECT_FALSE(with([](auto& model) { model.made.y = -1; }));
    EXPECT_FALSE(with([](auto& model) { model.made.z = ImportLimits::kLongestMillimetres + 1; }));
}

TEST(ModelFormTest, LiesInAnInventoryAndComesBack) {
    const auto bytes = packets::ModelWire::bytes_of(bench());
    EXPECT_EQ(packets::ModelWire::read_bytes(bytes), bench());
    EXPECT_FALSE(packets::ModelWire::read_bytes(ByteView{bytes}.first(bytes.size() - 1)));
    EXPECT_FALSE(packets::ModelWire::read_bytes(ByteBuffer(bytes.size())));
}

}  // namespace
}  // namespace vw::things
