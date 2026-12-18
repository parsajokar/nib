#ifndef OBSERVER_H
#define OBSERVER_H

#include <vector>

namespace Nib {

class Observer {
public:
    void Notify();

    virtual ~Observer() = default;

private:
    virtual void DoNotify() = 0;
};

class Subject {
public:
    void Attach(Observer *o);
    void Detach(Observer *o);
    void NotifyObservers();

    virtual ~Subject() = 0;

private:
    std::vector<Observer *> m_Observers;
};

} // namespace Nib

#endif
