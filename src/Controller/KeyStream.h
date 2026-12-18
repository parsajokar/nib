#ifndef KEY_STREAM_H
#define KEY_STREAM_H

#include "Controller/Input.h"
#include "Model/Keys.h"

#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace Nib {

class KeyStream : public InputSource {
public:
    explicit KeyStream(InputSource &input);

    bool StartRecording(Key reg);
    void StopRecording();

    bool IsRecording() const
    {
        return m_Register.has_value();
    }

    void Unrecord(size_t n);

    bool Play(Key reg, size_t count);
    void StopPlaying();

    bool IsPlaying() const
    {
        return !m_Playbacks.empty();
    }

    void StartChange(std::vector<Key> keys, size_t count);

    void EndChange()
    {
        m_ChangeOpen = false;
    }

    size_t GetChangeCount() const
    {
        return m_ChangeCount;
    }

    bool PlayChange(size_t count);

private:
    struct Playback {
        std::vector<Key> keys;
        size_t next = 0;
        size_t repeats = 1;
    };

    std::optional<Key> DoReadKey() override;
    std::optional<Key> ReadInput();
    Key TakePlayedKey();
    void DropFinished();

    static bool IsRegister(Key reg);
    static bool IsTypedKey(Key key);

    InputSource &m_Input;
    std::map<Key, std::vector<Key>> m_Macros;
    std::optional<Key> m_Register;
    std::vector<Key> m_RecordedKeys;
    std::vector<Playback> m_Playbacks;
    std::optional<Key> m_LastPlayed;
    std::vector<Key> m_ChangeKeys;
    size_t m_ChangeCount = 1;
    bool m_ChangeOpen = false;
};

} // namespace Nib

#endif
