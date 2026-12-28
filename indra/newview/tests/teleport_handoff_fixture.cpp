// PPD-921, PPD-923. The Python driver inserts the production method bodies.
// No simulator, network connection or UI is created. Stand-ins stop at the
// clock, floater, serialization and message system boundaries.
#include <algorithm>
#include <cassert>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using F32 = float;
using S32 = int;
std::ostringstream info, warnings;
#define LL_INFOS(...) info
#define LL_WARNS(...) warnings
#define LL_ERRS(...) info
#define LL_ENDL '\n'
#define LL_PROFILE_ZONE_SCOPED_CATEGORY_APP
#define llmin std::min

struct Timer {
    float elapsed = 0;
    float getElapsedTimeF32() const { return elapsed; }
    void reset() { elapsed = 0; }
} gTeleportDisplayTimer, gTeleportArrivalTimer;
bool gTeleportDisplay = true, avatar_valid = true;
struct Avatar { int getAttachmentCount() const { return 16; } } avatar;
auto* gAgentAvatarp = &avatar;
bool isAgentAvatarValid() { return avatar_valid; }
struct Slot { bool connected() { return false; } void disconnect() {} };
struct LLAgent {
    // @STATE@
    ETeleportState mTeleportState = TELEPORT_START;
    ETeleportState getTeleportState() const { return mTeleportState; }
    void setTeleportState(ETeleportState value) { mTeleportState = value; }
    std::string mTeleportMessage;
    const auto& getTeleportMessage() const { return mTeleportMessage; }
    void setTeleportMessage(const std::string& value) { mTeleportMessage = value; }
    static inline std::map<std::string,std::string> sTeleportProgressMessages{
        {"requesting","Requesting"}, {"arriving","Arriving"}};
    bool mbTeleportKeepsLookAt = true, mTPNeedsNeabyChatSeparator = true;
    bool mIsMaturityRatingChangingDuringTeleport = true;
    void *mRegionp{}, *mTeleportRequest{}, *mTeleportCanceled{};
    Slot mTeleportFinishedSlot, mTeleportFailedSlot;
    void sheduleTeleportIM() {}
    void cleanup();
} gAgent;
struct ALFloaterProgressView {
    bool visible = false, cancel = true;
    float percent = 0;
    std::string text;
    void setShowProgress(bool value) { visible = value; }
    void setProgressCancelButtonVisible(bool value, const char*) { cancel = value; }
    void setProgressPercent(float value) { percent = value; }
    void setProgressString(const std::string& value) { text = value; }
} progress;
struct LLFloaterReg {
    template<class T> static T* getTypedInstance(const char*) { return &progress; }
};
int gSavedSettings;
template<class T> struct LLCachedControl {
    LLCachedControl(int,const char*) {}
    T operator()() const { return 1; }
    operator T() const { return 1; }
};
struct LLTrans { static const char* getString(const char* key) { return key; } };
struct Camera { void resetView(bool,bool) {} } gAgentCamera;
struct Textures { bool mForceResetTextureStats = false; } gTextureList;
// @BASE@
// @ATTACHMENTS@
// @EXPIRY@
// @CLEANUP@
// @DISPLAY@

bool gDoDisconnect = false, gDisconnected = false;
struct LLSD {
    std::string text;
    std::map<std::string,std::string> fields;
    std::string& operator[](const char* key) { return fields[key]; }
    operator const std::string&() const { return text; }
};
struct LLSDSerialize {
    static void fromBinary(LLSD& value, std::istream& in, size_t) { in >> value.text; }
};
struct LLError { struct LLUserWarningMsg { static void showOutOfMemory() {} }; };
std::vector<std::string> dispatched;
struct LLMessageSystem {
    static void dispatch(const std::string& name, LLSD& message) {
        dispatched.push_back(message["sender"] + "/" + name + "/" + message["body"]);
    }
};
struct LLEventPollImpl {
    std::string mSenderIp = "original-simulator-source";
    // @DECLARATION@
    auto post(std::string msg_name, std::string body_str) {
        std::function<void()> work;
        // @WORK@
        return work;
    }
};
// @HANDLER@

int main(int argc, char** argv)
{
    assert(argc == 2);
    const std::string group(argv[1]);
    if (group == "dispatch")
    {
        auto poll = std::make_unique<LLEventPollImpl>();
        auto late = poll->post("TeleportFinish", "accepted");
        auto during = poll->post("TeleportFinish", "disconnecting");
        auto after = poll->post("TeleportFinish", "disconnected");
        poll.reset();
        late();
        gDoDisconnect = true;
        during();
        gDoDisconnect = false;
        gDisconnected = true;
        after();
        assert(dispatched.size() == 1 && dispatched.front() == "original-simulator-source/TeleportFinish/accepted");
        return 0;
    }

    update_tp_display(false);
    assert(gAgent.mTeleportState == LLAgent::TELEPORT_REQUESTED && progress.visible);
    gTeleportDisplayTimer.elapsed = 51.37f;
    gAgent.setTeleportMessage("Sending");
    update_tp_display(false);
    assert(progress.visible && progress.text == "Sending" && warnings.str().empty());
    if (group == "teardown")
    {
        gAgent.cleanup();
        avatar_valid = false;
        update_tp_display(false);
        assert(!gTeleportDisplay && !progress.visible && warnings.str().empty());
        assert(gAgent.mTeleportState == LLAgent::TELEPORT_NONE && gAgent.mTeleportMessage.empty());

        // A live request with no remaining allowance must still expire.
        gAgent.setTeleportState(LLAgent::TELEPORT_START);
        gTeleportDisplay = true;
        update_tp_display(false);
        gTeleportDisplayTimer.elapsed = 16;
        update_tp_display(false);
        assert(!gTeleportDisplay && !progress.visible && !warnings.str().empty());
        return 0;
    }
    assert(group == "arrival");
    gAgent.setTeleportState(LLAgent::TELEPORT_START_ARRIVAL);
    update_tp_display(false);
    assert(progress.text == "Arriving" && progress.percent == 75 && !progress.cancel);
    gTeleportArrivalTimer.elapsed = 2;
    update_tp_display(false);
    update_tp_display(false);
    assert(!gTeleportDisplay && !progress.visible && warnings.str().empty());
}
