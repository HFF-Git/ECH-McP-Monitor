//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - Version file
//
//----------------------------------------------------------------------------------------
// This file just keeps tack of the version and build id. On each GIT commit
// the BUILD_ID is incremented.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Version file
// Copyright (C) 2026 - 2027 Helmut Fieres
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
// FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more details.
// You should have received a copy of the GNU General Public License along with
// this program. If not, see <http://www.gnu.org/licenses/>.
//
//----------------------------------------------------------------------------------------
#pragma once

//----------------------------------------------------------------------------------------
// The program version data. The build ID is incremented for each commit to the 
// main branch.
//
//----------------------------------------------------------------------------------------
const char MONITOR_VERSION[ ] = "A.01.00";
const char MONITOR_GIT_BRANCH[ ] = "main";
const int  MONITOR_BUILD_ID = 1;

#if __APPLE__
constexpr bool MONITOR_ON_APPLE = true;
#else
constexpr bool MONITOR_ON_APPLE = false;
#endif