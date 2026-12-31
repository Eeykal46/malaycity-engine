// C++, tools/gta_harness/real_data.h, Linux x86_64. Angka kendalian SEBENAR dari handling.cfg di luar repo (GTA_DATA=<folder>), untuk
// ukuran di mesin sendiri: data game tak masuk repo, jadi CI guna angka buatan ujian. Susunan medan = cHandlingDataMgr::LoadHandlingData.
#pragma once
#include "Code/Vehicles/handlingMgr.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static bool real_handling(const char *name, tVehicleType id)
{
    const char *folder = getenv("GTA_DATA");
    if (!folder)
        return false;
    FILE *in = fopen((std::string(folder) + "/handling.cfg").c_str(), "rb");
    if (!in)
        return false;
    char line[1024];
    bool found = false;
    while (fgets(line, sizeof(line), in))
    {
        std::vector<std::string> w;
        for (char *s = strtok(line, " \t\r\n"); s; s = strtok(NULL, " \t\r\n"))
            w.push_back(s);
        const bool extra = !w.empty() && (w[0] == "!" || w[0] == "$" || w[0] == "%");
        if (w.size() < 15 || w[extra ? 1 : 0] != name)
            continue;
        const auto f = [&](size_t n) { return n < w.size() ? (float)atof(w[n].c_str()) : 0.0f; };
        if (!extra)
        {
            tHandlingData *h = mod_HandlingManager.GetPointer(id);
            h->fMass = f(1), h->fTurnMass = f(2), h->fDragCoeff = f(3), h->CentreOfMass = CVector(f(4), f(5), f(6));
            h->nPercentSubmerged = (uint8)f(7), h->fTractionMultiplier = f(8), h->fTractionLoss = f(9), h->fTractionBias = f(10);
            h->Transmission.m_nNumberOfGears = (uint8)f(11), h->Transmission.m_fMaxVelocity = f(12);
            h->Transmission.m_fEngineAcceleration = f(13), h->Transmission.m_fEngineInertia = f(14);
            h->Transmission.m_nDriveType = w[15][0], h->Transmission.m_nEngineType = w[16][0];
            h->fBrakeDeceleration = f(17), h->fBrakeBias = f(18), h->bABS = f(19) != 0.0f, h->fSteeringLock = f(20);
            h->fSuspensionForce = f(21), h->fSuspensionDamping = f(22), h->fSuspensionHighSpdComDamp = f(23);
            h->fSuspensionUpperLimit = f(24), h->fSuspensionLowerLimit = f(25), h->fSuspensionBias = f(26), h->fSuspensionAntiDive = f(27);
            h->fSeatOffsetDist = f(28), h->fCollisionDamageMultiplier = f(29);
            h->mFlags = (uint32)strtoul(w[31].c_str(), NULL, 16), h->hFlags = (uint32)strtoul(w[32].c_str(), NULL, 16);
            h->Transmission.m_nFlags = h->hFlags;
            mod_HandlingManager.ConvertDataToGameUnits(h);
        }
        else if (w[0] == "!")
        {
            tBikeHandlingData *b = mod_HandlingManager.GetBikePointer(id);
            float *to = &b->fLeanFwdCOMMult;
            for (size_t n = 2; n <= 16; ++n)
                *to++ = f(n);
            mod_HandlingManager.ConvertBikeDataToGameUnits(b);
        }
        else if (w[0] == "$")
        {
            tFlyingHandlingData *p = mod_HandlingManager.GetFlyingPointer(id);
            float *to = &p->fThrust;
            for (size_t n = 2; n <= 16; ++n)
                *to++ = f(n);
            p->vecTurnRes = CVector(f(17), f(18), f(19)), p->vecSpeedRes = CVector(f(20), f(21), f(22));
        }
        else
        {
            tBoatHandlingData *b = mod_HandlingManager.GetBoatPointer(id);
            float *to = &b->fThrustOffsetY;
            for (size_t n = 2; n <= 8; ++n)
                *to++ = f(n);
            b->vecMoveResistance = CVector(f(9), f(10), f(11)), b->vecTurnResistance = CVector(f(12), f(13), f(14)), b->Look_L_R_CamHeight = f(15);
        }
        found = true;
    }
    fclose(in);
    return found;
}
