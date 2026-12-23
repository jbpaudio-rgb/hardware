// Switch arriere : fondu, coupure analogique, veille. Aucune dependance materielle, teste par tests/power_test.cpp
#pragma once
#include <cstdint>
namespace chaos
{
struct Power
{
    bool     on = true, asleep = false, open = false; // open : sorties analogiques ouvertes
    uint32_t openT = 2000;                            // VMID et les condensateurs sont stables apres 2 s
    void Boot(bool closed) { if(closed) { on = false; asleep = true; } }
    // Une fois par milliseconde. closed : contact a la masse. Rend 1 au reveil, -1 a l'extinction, 0 sinon
    int Tick(bool closed, uint32_t now)
    {
        int ev = 0; if(now > 2000) warm_ = true;
        if(closed != on) bounceT_ = now; // la switch et l'etat sont d'accord
        else if(now - bounceT_ > 30)     // 30 ms sans rebond
        {
            on = !on; bounceT_ = now;
            if(on) { asleep = false; if(warm_) openT = now + 60; ev = 1; }
            else { offT_ = now; ev = -1; }
        }
        if(!on && !asleep && now - offT_ > 250) { open = false; asleep = true; } // le fondu du moteur est fini
        if(on && !open && (int32_t)(now - openT) > 0) open = true;
        return ev;
    }
  private:
    uint32_t bounceT_ = 0, offT_ = 0; bool warm_ = false;
};
}
