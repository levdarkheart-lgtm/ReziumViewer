"""Compile the parcel controls against deterministic parcel and transport boundaries."""

from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
FUNCTIONS = {
    "llviewermedia.cpp": ("bool LLViewerMedia::hasParcelAudio", "std::string LLViewerMedia::getParcelAudioURL",
                          "bool LLViewerMedia::isParcelAudioPlaying"),
    "llvieweraudio.cpp": ("bool LLViewerAudio::playParcelMusic", "bool LLViewerAudio::isPlayingStream",
                          "void LLViewerAudio::startInternetStreamWithAutoFade",
                          "void LLViewerAudio::stopInternetStreamWithAutoFade"),
    "llviewerparcelmedia.cpp": ("void LLViewerParcelMedia::stopIfPlayingStream", "void LLViewerParcelMedia::play("),
    "llviewerparcelmediaautoplay.cpp": ("static bool isParcelMusicMirror",),
    "llpanelnearbymedia.cpp": ("bool LLPanelNearByMedia::canPlayParcelMusic", "void LLPanelNearByMedia::toggleParcelMusic",
                               "void LLPanelNearByMedia::onClickParcelAudioPlay",
                               "void LLPanelNearByMedia::onClickParcelAudioStop",
                               "void LLPanelNearByMedia::onClickEnableParcelMedia"),
}


def emit(output):
    bodies = []
    for name, signatures in FUNCTIONS.items():
        text = (HERE.parent / name).read_text()
        for signature in signatures:
            start = text.index(signature)
            bodies.append(text[start:text.index("\n}", start) + 2])
    fixture = (HERE / "parcel_music_fixture.cpp").read_text()
    output.write_text(fixture.replace("// @PRODUCTION_BODIES@", "\n\n".join(bodies)))


if __name__ == "__main__":
    emit(Path(sys.argv[1]))
