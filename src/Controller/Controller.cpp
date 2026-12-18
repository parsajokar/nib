#include "Controller/Controller.h"
#include "Model/Keys.h"

#include <optional>

namespace Nib {

Controller::Controller(Editor &editor, InputSource &input, Viewport &viewport):
    m_Editor{editor},
    m_Keys{input},
    m_Parser{m_Keys, viewport},
    m_Normal{m_Keys, m_Parser},
    m_Visual{m_Keys, m_Parser}
{
}

Mode &Controller::GetCurrentMode()
{
    switch (m_Editor.GetMode()) {
    case EditMode::k_Insert:
        return m_Insert;

    case EditMode::k_Replace:
        return m_Replace;

    case EditMode::k_CommandLine:
        return m_CommandLine;

    case EditMode::k_Visual:
    case EditMode::k_VisualLine:
    case EditMode::k_VisualBlock:
        return m_Visual;

    case EditMode::k_Normal:
        break;
    }

    return m_Normal;
}

void Controller::Run()
{
    m_Editor.NotifyObservers();

    while (!m_Editor.IsQuitting()) {
        std::optional<Key> key = m_Keys.ReadKey();

        if (!key) {
            continue;
        }

        if (*key == Keys::k_Resize) {
            m_Editor.NotifyObservers();
            continue;
        }

        GetCurrentMode().HandleKey(m_Editor, *key);

        if (m_Editor.TakeFailure()) {
            m_Keys.StopPlaying();
        }

        if (m_Editor.GetMode() == EditMode::k_Normal) {
            m_Keys.EndChange();
            if (!m_Keys.IsPlaying()) {
                m_Editor.GetDocument().CloseUndoGroup();
            }
        }
    }
}

} // namespace Nib
