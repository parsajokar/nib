#include "Model/Observer.h"

namespace Nib {

void Observer::Notify()
{
    DoNotify();
}

void Subject::Attach(Observer *o)
{
    m_Observers.push_back(o);
}

void Subject::Detach(Observer *o)
{
    std::erase(m_Observers, o);
}

void Subject::NotifyObservers()
{
    for (Observer *o : m_Observers) {
        o->Notify();
    }
}

Subject::~Subject()
{
}

} // namespace Nib
