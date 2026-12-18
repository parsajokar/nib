#include "Controller/KeyStream.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>

namespace Nib {

KeyStream::KeyStream(InputSource &input):
    m_Input{input}
{
}

bool KeyStream::StartRecording(Key reg)
{
    if (!IsRegister(reg)) {
        return false;
    }

    m_Recording = true;
    m_Register = std::tolower(reg);
    m_RecordedKeys = std::isupper(reg) ? m_Macros[m_Register] : std::vector<Key>{};

    return true;
}

void KeyStream::StopRecording()
{
    m_Macros[m_Register] = std::move(m_RecordedKeys);
    m_RecordedKeys.clear();
    m_Recording = false;
}

bool KeyStream::IsRecording() const
{
    return m_Recording;
}

void KeyStream::Unrecord(size_t n)
{
    if (!m_Recording) {
        return;
    }

    m_RecordedKeys.resize(m_RecordedKeys.size() - std::min(n, m_RecordedKeys.size()));
}

bool KeyStream::Play(Key reg, size_t count)
{
    Key name = reg == '@' ? m_LastPlayed : reg;
    if (!IsRegister(name)) {
        return false;
    }

    name = std::tolower(name);
    auto found = m_Macros.find(name);
    if (found == m_Macros.end() || found->second.empty()) {
        return false;
    }

    m_LastPlayed = name;
    m_Playbacks.push_back({found->second, 0, std::max<size_t>(count, 1)});

    return true;
}

void KeyStream::StopPlaying()
{
    m_Playbacks.clear();
}

bool KeyStream::IsPlaying() const
{
    return !m_Playbacks.empty();
}

void KeyStream::StartChange(std::vector<Key> keys, size_t count)
{
    m_ChangeKeys = std::move(keys);
    m_ChangeCount = count;
    m_ChangeOpen = true;
}

void KeyStream::EndChange()
{
    m_ChangeOpen = false;
}

size_t KeyStream::GetChangeCount() const
{
    return m_ChangeCount;
}

bool KeyStream::PlayChange(size_t count)
{
    if (m_ChangeKeys.empty()) {
        return false;
    }

    std::vector<Key> keys;
    if (count > 1) {
        for (char digit : std::to_string(count)) {
            keys.push_back(digit);
        }
    }

    keys.insert(keys.end(), m_ChangeKeys.begin(), m_ChangeKeys.end());
    m_Playbacks.push_back({std::move(keys), 0, 1});

    return true;
}

Key KeyStream::DoReadKey()
{
    Key key = m_Playbacks.empty() ? ReadInput() : TakePlayedKey();
    if (m_ChangeOpen && IsTypedKey(key)) {
        m_ChangeKeys.push_back(key);
    }

    return key;
}

Key KeyStream::ReadInput()
{
    Key key = m_Input.ReadKey();
    if (m_Recording && IsTypedKey(key)) {
        m_RecordedKeys.push_back(key);
    }

    return key;
}

Key KeyStream::TakePlayedKey()
{
    Playback &top = m_Playbacks.back();
    Key key = top.keys[top.next];
    ++top.next;
    DropFinished();

    return key;
}

void KeyStream::DropFinished()
{
    while (!m_Playbacks.empty() && m_Playbacks.back().next == m_Playbacks.back().keys.size()) {
        Playback &top = m_Playbacks.back();
        if (top.repeats > 1) {
            --top.repeats;
            top.next = 0;
            return;
        }

        m_Playbacks.pop_back();
    }
}

bool KeyStream::IsRegister(Key reg)
{
    return Keys::IsPrintable(reg) && std::isalpha(reg);
}

bool KeyStream::IsTypedKey(Key key)
{
    return key != Keys::k_None && key != Keys::k_Resize;
}

} // namespace Nib
