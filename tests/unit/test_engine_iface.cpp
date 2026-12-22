// The engine interface must be implementable by a trivial mock and usable through the base class.
#include <gtest/gtest.h>

#include "engine.hpp"

using namespace subs;

namespace {

class NeverCancel : public CancelToken {
public:
    bool cancelled() const override { return false; }
};

class AlwaysCancel : public CancelToken {
public:
    bool cancelled() const override { return true; }
};

class MockEngine : public IAsrEngine {
public:
    EngineCaps caps() const override {
        EngineCaps c;
        c.id = "mock";
        c.pads_input = true;
        return c;
    }
    Status load(const std::string&, int, bool) override { return Status{}; }
    Status transcribe(const Window16k& w, Hypothesis& out, const CancelToken& cancel) override {
        if (cancel.cancelled()) return Status::error(ErrorCode::Cancelled, "cancelled");
        out.text = "n=" + std::to_string(w.n);
        return Status{};
    }
    std::unique_ptr<IAsrStream> open_stream() override { return nullptr; }
    void unload() override {}
};

TEST(EngineInterface, MockWorksThroughTheBaseClass) {
    std::unique_ptr<IAsrEngine> e = std::make_unique<MockEngine>();
    float pcm[160] = {};
    Window16k w;
    w.pcm = pcm;
    w.n = 160;
    Hypothesis h;
    EXPECT_TRUE(e->load("model", 2, false).ok());
    EXPECT_TRUE(e->transcribe(w, h, NeverCancel{}).ok());
    EXPECT_EQ(h.text, "n=160");
    EXPECT_TRUE(e->caps().pads_input);
}

TEST(EngineInterface, CancellationIsReportedAsAStatus) {
    MockEngine e;
    Window16k w;
    Hypothesis h;
    const Status s = e.transcribe(w, h, AlwaysCancel{});
    EXPECT_EQ(s.code, ErrorCode::Cancelled);
}

}  // namespace
