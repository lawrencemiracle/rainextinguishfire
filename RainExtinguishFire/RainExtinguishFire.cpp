#include "plugin.h"
#include "CCullZones.h"
#include "CFireManager.h"
#include "CWeather.h"
#include "CGame.h"

using namespace plugin;

// Cull zone array may be relocated by other mods, so read its address from the game code.
static CCullZone* gAttributeZones = nullptr;
static unsigned int maxFires = 0;

static bool IsInNoRainZone(const CVector& pos)
{
    if (!gAttributeZones || CCullZones::NumAttributeZones <= 0)
        return false;

    for (int i = 0; i < CCullZones::NumAttributeZones; ++i)
    {
        if ((gAttributeZones[i].flags & ATTRZONE_NORAIN) && gAttributeZones[i].zoneDef.IsPointWithin(pos))
            return true;
    }
    return false;
}

class RainExtinguishFire
{
public:
    RainExtinguishFire()
    {
        Events::processScriptsEvent += []
        {
            if (maxFires == 0) {
                gAttributeZones = injector::ReadMemory<CCullZone*>(0x72DAF9 + 1, true);
                maxFires = injector::ReadMemory<uint32_t>(0x538BF4 + 4, true) * 10;
                return;
            }

            float rainIntensity = CWeather::Rain - 0.3f;
            if (rainIntensity > 0.1f && CGame::currArea == 0)
            {
                rainIntensity *= 0.75f;

                for (unsigned int i = 0; i < maxFires; ++i)
                {
                    CFire& fire = gFireManager.m_aFires[i];

                    // Skip empty fires and fires created by mission scripts (e.g. the weed burning mission)
                    if (fire.m_fStrength > 0.0f && !fire.m_nFlags.bCreatedByScript)
                    {
                        CVector firePos = fire.m_vecPosition;
                        if (!IsInNoRainZone(firePos))
                        {
                            // use default game call to extinguish point with water; safer
                            gFireManager.ExtinguishPointWithWater(firePos, 0.5f, rainIntensity);
                        }
                    }
                }
            }
        };
    }
} rainExtinguishFire;
