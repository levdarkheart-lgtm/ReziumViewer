// PPD-903. Exercise the compiled click, fade and parcel-media paths without
// opening a connection, instantiating CEF or changing viewer preferences.
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <strings.h>
#define stricmp strcasecmp

#define CHECK(x) do { if (!(x)) { std::cerr << "Failed at " << __LINE__ << " " #x << '\n'; std::abort(); } } while (false)
#define LL_DEBUGS(tag) if (false) std::cerr
#define LL_WARNS(tag) if (false) std::cerr
#define LL_ENDL std::endl
using U8 = unsigned char;
using LLUUID = int;
using S32 = int;
constexpr int FMODEX_STREAM_BUFFER_SIZE = 7000;
constexpr int FMODEX_DECODE_BUFFER_SIZE = 1000;

template<typename T> struct Instance
{
    static T* getInstance() { static T instance; return &instance; }
};
struct LLStringUtil
{
    static inline const std::string null;
    static void trim(std::string_view& text)
    {
        while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
        while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
    }
    static void trim(std::string& text) { std::string_view view(text); trim(view); text = std::string(view); }
};
struct Settings
{
    bool music = true, media = true;
    bool getBOOL(std::string_view key) const { return key == "AudioStreamingMusic" ? music : media; }
} gSavedSettings;
template<typename T> struct LLCachedControl
{
    Settings& settings;
    const char* key;
    operator T() const { return settings.getBOOL(key); }
};
struct LLStreamingAudioInterface
{
    bool supportsAdjustableBufferSizes() { return false; }
    void setBufferSizes(int, int) {}
};
struct LLAudioEngine
{
    enum State { AUDIO_PLAYING, AUDIO_PAUSED, AUDIO_STOPPED } state = AUDIO_STOPPED;
    std::string url;
    int starts = 0, resumes = 0;
    LLStreamingAudioInterface stream;
    LLStreamingAudioInterface* getStreamingAudioImpl() { return &stream; }
    State isInternetStreamPlaying() { return state; }
    std::string getInternetStreamURL() { return url; }
    void startInternetStream(const std::string& s)
    {
        if (!s.empty()) { ++starts; state = AUDIO_PLAYING; }
        url = s;
    }
    void stopInternetStream() { state = AUDIO_STOPPED; }
    void pauseInternetStream(bool paused) { CHECK(!paused); ++resumes; state = AUDIO_PLAYING; }
} engine, *gAudiop = &engine;
struct LLParcel
{
    std::string music, video;
    const std::string& getMusicURL() const { return music; }
    const std::string& getMediaURL() const { return video; }
    const char* getMediaType() const { return "video/mp4"; }
    int getMediaID() const { return 1; }
    int getMediaAutoScale() const { return 0; }
    int getMediaLoop() const { return 0; }
    int getMediaWidth() const { return 320; }
    int getMediaHeight() const { return 180; }
} parcel;
struct LLViewerParcelMgr : Instance<LLViewerParcelMgr>
{
    LLParcel* current = &parcel;
    LLParcel* getAgentParcel() { return current; }
};
struct LLViewerParcelAskPlay : Instance<LLViewerParcelAskPlay>
{
    void cancelForURL(const std::string&) {}
};
struct LLMIMETypes { static std::string getDefaultMimeType() { return "none/none"; } };
struct LLViewerParcelMediaAutoPlay { static void playStarted() {} };
struct Video
{
    std::string url;
    int starts = 0;
    const std::string& getMediaURL() { return url; }
    std::string getMimeType() { return parcel.getMediaType(); }
    int getMediaTextureID() { return parcel.getMediaID(); }
    void setIsParcelMedia(bool) {}
    void setDisabled(bool) { url.clear(); }
    void navigateTo(const std::string& s, const std::string&, bool) { ++starts; url = s; }
    void play() { ++starts; }
} video;
struct LLViewerMedia : Instance<LLViewerMedia>
{
    bool hasParcelAudio();
    std::string getParcelAudioURL();
    bool isParcelAudioPlaying();
    Video* newMediaImpl(int, int, int, int, int) { return &video; }
};
struct LLViewerParcelMedia : Instance<LLViewerParcelMedia>
{
    Video* mMediaImpl = nullptr;
    void play(LLParcel*);
    void stop() { mMediaImpl = nullptr; }
    void stopIfPlayingStream(const std::string&);
};
struct LLViewerAudio : Instance<LLViewerAudio>
{
    enum { FADE_IDLE, FADE_IN, FADE_OUT } mFadeState = FADE_IDLE;
    bool mDone = true;
    std::string mNextStreamURI;
    const std::string& getNextStreamURI() const { return mNextStreamURI; }
    bool playParcelMusic();
    bool isPlayingStream(const std::string&) const;
    void startInternetStreamWithAutoFade(const std::string&);
    void stopInternetStreamWithAutoFade();
    void startFading() { mDone = false; }
    void registerIdleListener() {}
};
struct LLPanelNearByMedia
{
    bool mParcelAudioAutoStart = false, mListDirty = false;
    bool canPlayParcelMusic() const;
    void toggleParcelMusic();
    void onClickParcelAudioPlay();
    void onClickParcelAudioStop();
    void onClickEnableParcelMedia();
};

// @PRODUCTION_BODIES@

int main()
{
    LLPanelNearByMedia panel;
    auto* media = LLViewerParcelMedia::getInstance();
    auto* audio = LLViewerAudio::getInstance();
    const std::string radio = "https://example.invalid/Live?feed=1";
    parcel.video = radio;
    parcel.music = "  ";
    CHECK(!panel.canPlayParcelMusic());
    panel.toggleParcelMusic();
    CHECK(engine.starts == 0 && video.starts == 0);
    parcel.music = " " + radio + " ";
    gSavedSettings.music = false;
    panel.toggleParcelMusic();
    CHECK(!panel.canPlayParcelMusic() && !isParcelMusicMirror(radio));
    gSavedSettings.music = true;
    gAudiop = nullptr;
    CHECK(!panel.canPlayParcelMusic());
    gAudiop = &engine;
    CHECK(panel.canPlayParcelMusic() && isParcelMusicMirror(" " + radio));
    CHECK(!isParcelMusicMirror("https://example.invalid/live?feed=1"));
    CHECK(!isParcelMusicMirror("https://example.invalid/Live?feed=2"));

    panel.toggleParcelMusic();
    CHECK(engine.starts == 1 && engine.url == radio && video.starts == 0 && panel.mParcelAudioAutoStart);
    media->play(&parcel);
    CHECK(video.starts == 0 && !media->mMediaImpl);
    panel.toggleParcelMusic();
    CHECK(!panel.mParcelAudioAutoStart && engine.url.empty() && isParcelMusicMirror(radio));

    panel.onClickEnableParcelMedia();
    CHECK(media->mMediaImpl && video.starts == 1 && engine.url.empty());
    panel.toggleParcelMusic();
    CHECK(!media->mMediaImpl && engine.url == radio && video.starts == 1);
    panel.onClickEnableParcelMedia();
    CHECK(media->mMediaImpl && engine.url.empty() && video.starts == 2);

    parcel.video = "https://example.invalid/Live?feed=2";
    panel.onClickEnableParcelMedia();
    panel.toggleParcelMusic();
    CHECK(media->mMediaImpl && video.url == parcel.video && engine.url == radio);
    engine.state = LLAudioEngine::AUDIO_PAUSED;
    panel.toggleParcelMusic();
    CHECK(engine.resumes == 1 && engine.url == radio && media->mMediaImpl);
    engine.state = LLAudioEngine::AUDIO_STOPPED;
    panel.toggleParcelMusic();
    CHECK(engine.starts == 4 && engine.url == radio && media->mMediaImpl);
    panel.toggleParcelMusic();
    CHECK(engine.url.empty() && media->mMediaImpl && !panel.mParcelAudioAutoStart);

    engine.state = LLAudioEngine::AUDIO_PAUSED;
    audio->mNextStreamURI = engine.url = "https://example.invalid/old";
    panel.toggleParcelMusic();
    CHECK(engine.resumes == 1 && engine.url == radio && audio->isPlayingStream(radio));
    panel.toggleParcelMusic();
    CHECK(engine.url.empty());
    audio->mFadeState = LLViewerAudio::FADE_OUT;
    audio->mNextStreamURI = radio;
    CHECK(audio->isPlayingStream(radio) && !audio->isPlayingStream(parcel.video));
    audio->mFadeState = LLViewerAudio::FADE_IN;
    CHECK(audio->isPlayingStream(radio));
    engine.url = radio;
    engine.state = LLAudioEngine::AUDIO_PAUSED;
    CHECK(!audio->isPlayingStream(radio));
    LLViewerParcelMgr::getInstance()->current = nullptr;
    CHECK(!panel.canPlayParcelMusic() && !isParcelMusicMirror(radio));
}
