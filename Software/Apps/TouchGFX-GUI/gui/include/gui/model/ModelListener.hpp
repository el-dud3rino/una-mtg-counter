#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include <gui/common/FrontendApplication.hpp>

class ModelListener
{
public:
    ModelListener() : model(nullptr) {}

    virtual ~ModelListener() {}

    void bind(Model *m)
    {
        model = m;
    }

    /** @brief Something on screen changed: a total, a change, the log or a setting. */
    virtual void onGameChanged() {}

protected:
    Model *model;
};

#endif // MODELLISTENER_HPP
