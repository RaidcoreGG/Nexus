///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Common.h
/// Description  :  Common helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

///----------------------------------------------------------------------------------------------------
/// NO_DEFAULT_CASE:
/// 	The default case of a switch that covers every value of aVariable. Throws if it is reached.
///----------------------------------------------------------------------------------------------------
#define NO_DEFAULT_CASE(aVariable) default: { throw "No valid case for switch variable '" #aVariable "'"; }
