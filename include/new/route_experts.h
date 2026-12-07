#pragma once

#include "../global.h"

/**
 * \file route_experts.h
 * \brief Route Experts: one talk-only Ace Trainer per area who battles once every other trainer there is beaten,
 *		  then gives a Z-A Mega Stone for the active mode.
 */

//Exported Functions
void ResetRouteExpertsForModeSwitch(void);

//Script Functions
void RouteExpert_CheckAreaCleared(void);
