#ifndef MAINPRESENTER_HPP
#define MAINPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class MainView;

class MainPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    MainPresenter(MainView &v);
    virtual ~MainPresenter() {}

    void activate() override;
    void deactivate() override;

    void onGameChanged() override;

    const ManaLife::Game &game() const { return model->game(); }

    void adjust(uint8_t player, int16_t delta) { model->adjust(player, delta); }

    void newGame()               { model->game().newGame(); model->save(); }
    void cycleStartLife()        { model->game().cycleStartLife(); model->save(); }
    void cyclePlayers()          { model->game().cyclePlayers(); model->save(); }
    void adjustCommander(uint8_t player, uint8_t source, int16_t delta)
    {
        model->adjustCommander(player, source, delta);
    }
    void cycleMana(uint8_t p, int8_t step = 1) { model->game().cycleMana(p, step); model->save(); }
    void save()                  { model->save(); }
    void exit()                  { model->exitApp(); }

private:
    MainPresenter();

    MainView &view;
};

#endif // MAINPRESENTER_HPP
