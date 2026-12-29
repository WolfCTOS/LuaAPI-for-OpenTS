/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

// The announcement registry: the built-in speech table and the EVA.INI registry reader.

#include "vox.h"

#include "dbgprint.h"
#include "ini.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdlib>
#include <iterator>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/*
**	This elaborates all the EVA speech voices.
*/
char const * Speech[VOX_COUNT] = {
	"00-I026",		/// VOX_ACCOMPLISHED
	"00-I028",		/// VOX_FAIL
	"00-I064",		/// VOX_NO_FACTORY
	"00-I018",		/// VOX_CONSTRUCTION
	"00-I076",		/// VOX_UNIT_READY
	"00-I032",		/// VOX_NEW_CONSTRUCT
	"00-I016",		/// VOX_DEPLOY
	"00-I008",		/// VOX_STRUCTURE_DESTROYED
	"00-I022",		/// VOX_NO_CASH
	"00-I012",		/// VOX_CONTROL_EXIT
	"00-I038",		/// VOX_REINFORCEMENTS
	"00-I220",		/// VOX_CANCELED
	"00-I216",		/// VOX_BUILDING
	"00-I024",		/// VOX_LOW_POWER
	"00-I082",		/// VOX_BASE_UNDER_ATTACK
	"00-I034",		/// VOX_PRIMARY_SELECTED
	"00-I074",		/// VOX_UNIT_LOST
	"00-I042",		/// VOX_SELECT_TARGET
	"00-I044",		/// VOX_NEED_MO_CAPACITY
	"00-I218",		/// VOX_SUSPENDED
	"00-I040",		/// VOX_REPAIRING
	"00-I062",		/// VOX_TRAINING
	"00-I068",		/// VOX_UPGRADE_ARMOR
	"00-I070",		/// VOX_UPGRADE_FIREPOWER
	"00-I080",		/// VOX_UPGRADE_SPEED
	"00-I078",		/// VOX_UNIT_REPAIRED
	"00-I228",		/// VOX_STRUCTURE_SOLD
	"00-I090",		/// VOX_HARVESTER_UNDER_ATTACK
	"00-I172",		/// VOX_CLOAKED_DETECTED
	"00-I174",		/// VOX_SUBTERRANEAN_DETECTED
	"00-I122",		/// VOX_TIME_20
	"00-I124",		/// VOX_TIME_10
	"00-I126",		/// VOX_TIME_5
	"00-I128",		/// VOX_TIME_4
	"00-I130",		/// VOX_TIME_3
	"00-I132",		/// VOX_TIME_2
	"00-I134",		/// VOX_TIME_1
	"00-I226",		/// VOX_UNIT_SOLD
	"00-I056",		/// VOX_BUILDING_CAPTURED
	"00-I200",		/// VOX_CONTROL_ESTABLISHED
	"00-I176",		/// VOX_ION_STORM_APPROACHING
	"00-I178",		/// VOX_METEOR_STORM
	"00-I198",		/// VOX_NEW_TERRAIN
	"00-I150",		/// VOX_MISSILE_LAUNCH_DETECTED
	"00-I152",		/// VOX_CHEMICAL_MISSILE_READY
	"00-I154",		/// VOX_CLUSTER_MISSILE_READY
	"00-I156",		/// VOX_ION_CANNON_READY
	"00-I158",		/// VOX_EM_PULSE_CANNON_READY
	"00-I162",		/// VOX_FIRESTORM_DEFENSE_READY
	"00-I170",		/// VOX_FIRESTORM_DEFENSE_OFFLINE
	"00-I100",		/// VOX_PRIMARY_OBJECTIVE_ACHIEVED
	"00-I102",		/// VOX_SECONDARY_OBJECTIVE_ACHIEVED
	"00-I104",		/// VOX_TERTIARY_OBJECTIVE_ACHIEVED
	"00-I106",		/// VOX_QUATERNARY_OBJECTIVE_ACHIEVED
	"00-I194",		/// VOX_CRITICAL_UNIT_LOST
	"00-I196",		/// VOX_CRITICAL_STRUCTURE_LOST
	"00-I208",		/// VOX_MUTANT_SUPPLIES_FOUND
	"00-I210",		/// VOX_COMMANDOS_EN_ROUTE
	"00-I014",		/// VOX_BUILDING_INFILTRATED
	"00-I058",		/// VOX_TIMER_STARTED
	"00-I060",		/// VOX_TIMER_STOPPED
	"00-I118",		/// VOX_BRIDGE_REPAIRED
	"00-I180",		/// VOX_BASE_DEFENSES_OFFLINE
	"00-I230",		/// VOX_BUILDING_OFFLINE
	"00-I232",		/// VOX_BUILDING_ONLINE
	"00-I252",		/// VOX_PLAYER_HAS_RESIGNED
	"00-I268",		/// VOX_PLAYER_WAS_DEFEATED
	"00-I284",		/// VOX_YOU_ARE_VICTORIOUS
	"00-I286",		/// VOX_YOU_HAVE_LOST
	"00-I288",		/// VOX_YOU_HAVE_RESIGNED
	"00-I290",		/// VOX_MUTANT_COMMANDOS_AVAILABLE
	"00-I304",		/// VOX_ALLIANCE_FORMED
	"00-I306",		/// VOX_ALLIANCE_BROKEN
	"00-I308",		/// VOX_ALLY_ATTACK
	"00-I310",		/// VOX_TUTORIAL_POWER
	"00-I312",		/// VOX_TUTORIAL_BARRACKS
	"00-I314",		/// VOX_TUTORIAL_HAND_OF_NOD
	"00-I316",		/// VOX_TUTORIAL_REFINERY
	"00-I318",		/// VOX_TUTORIAL_SILOS
	"00-I344",		/// VOX_GDI_TAUNT_01
	"00-I346",		/// VOX_GDI_TAUNT_02
	"00-I348",		/// VOX_GDI_TAUNT_03
	"00-I352",		/// VOX_GDI_TAUNT_04
	"00-I356",		/// VOX_GDI_TAUNT_05
	"00-I360",		/// VOX_GDI_TAUNT_06
	"00-I370",		/// VOX_GDI_TAUNT_07
	"00-I372",		/// VOX_GDI_TAUNT_08
	"00-I374",		/// VOX_GDI_TAUNT_09
	"00-I376",		/// VOX_GDI_TAUNT_10
	"01-I342",		/// VOX_NOD_TAUNT_01
	"01-I350",		/// VOX_NOD_TAUNT_02
	"01-I352",		/// VOX_NOD_TAUNT_03
	"01-I356",		/// VOX_NOD_TAUNT_04
	"01-I360",		/// VOX_NOD_TAUNT_05
	"01-I362",		/// VOX_NOD_TAUNT_06
	"01-I364",		/// VOX_NOD_TAUNT_07
	"01-I366",		/// VOX_NOD_TAUNT_08
	"01-I368",		/// VOX_NOD_TAUNT_09
	"01-I378",		/// VOX_NOD_TAUNT_10
	"33-N000",		/// VOX_33_N000
	"33-N002",		/// VOX_33_N002
	"33-N004",		/// VOX_33_N004
	"33-N008",		/// VOX_33_N008
	"33-N010",		/// VOX_33_N010
	"33-N012",		/// VOX_33_N012
	"33-N014",		/// VOX_33_N014
	"33-N020",		/// VOX_33_N020
	"33-N022",		/// VOX_33_N022
	"33-N024",		/// VOX_33_N024
	"35-N000",		/// VOX_35_N000
	"35-N002",		/// VOX_35_N002
	"35-N004",		/// VOX_35_N004
	"35-N008",		/// VOX_35_N008
	"35-N010",		/// VOX_35_N010
	"35-N012",		/// VOX_35_N012
	"35-N014",		/// VOX_35_N014
	"40-N000",		/// VOX_40_N000_1
	"00-N000",		/// VOX_00_N000
	"00-N002",		/// VOX_00_N002
	"00-N004",		/// VOX_00_N004
	"00-N006",		/// VOX_00_N006
	"00-N018",		/// VOX_00_N018
	"00-N020",		/// VOX_00_N020
	"00-N022",		/// VOX_00_N022
	"00-N024",		/// VOX_00_N024
	"00-N032",		/// VOX_00_N032
	"00-N034",		/// VOX_00_N034
	"00-N040",		/// VOX_00_N040
	"00-N042",		/// VOX_00_N042
	"00-N044",		/// VOX_00_N044
	"00-N052",		/// VOX_00_N052
	"00-N054",		/// VOX_00_N054
	"00-N055",		/// VOX_00_N055
	"00-N056",		/// VOX_00_N056
	"00-N058",		/// VOX_00_N058
	"00-N059",		/// VOX_00_N059
	"01-N320",		/// VOX_01_N320
	"01-N322",		/// VOX_01_N322
	"01-N324",		/// VOX_01_N324
	"01-N326",		/// VOX_01_N326
	"00-N068",		/// VOX_00_N068
	"00-N070",		/// VOX_00_N070
	"00-N072",		/// VOX_00_N072
	"00-N074",		/// VOX_00_N074
	"00-N075",		/// VOX_00_N075
	"01-N900",		/// VOX_01_N900
	"01-N901",		/// VOX_01_N901
	"00-N084",		/// VOX_00_N084
	"00-N086",		/// VOX_00_N086
	"00-N088",		/// VOX_00_N088
	"00-N090",		/// VOX_00_N090
	"00-N092",		/// VOX_00_N092
	"00-N094",		/// VOX_00_N094
	"00-N096",		/// VOX_00_N096
	"00-N098",		/// VOX_00_N098
	"01-N328",		/// VOX_01_N328
	"01-N330",		/// VOX_01_N330
	"00-N112",		/// VOX_00_N112
	"00-N114",		/// VOX_00_N114
	"00-N128",		/// VOX_00_N128
	"00-N130",		/// VOX_00_N130
	"00-N132",		/// VOX_00_N132
	"00-N134",		/// VOX_00_N134
	"00-N136",		/// VOX_00_N136
	"00-N138",		/// VOX_00_N138
	"00-N140",		/// VOX_00_N140
	"00-N142",		/// VOX_00_N142
	"00-N156",		/// VOX_00_N156
	"00-N158",		/// VOX_00_N158
	"00-N160",		/// VOX_00_N160
	"00-N162",		/// VOX_00_N162
	"00-N166",		/// VOX_00_N166
	"00-N168",		/// VOX_00_N168
	"00-N180",		/// VOX_00_N180
	"00-N182",		/// VOX_00_N182
	"00-N188",		/// VOX_00_N188
	"00-N190",		/// VOX_00_N190
	"00-N192",		/// VOX_00_N192
	"00-N206",		/// VOX_00_N206
	"00-N208",		/// VOX_00_N208
	"00-N210",		/// VOX_00_N210
	"00-N224",		/// VOX_00_N224
	"00-N226",		/// VOX_00_N226
	"00-N228",		/// VOX_00_N228
	"00-N236",		/// VOX_00_N236
	"00-N238",		/// VOX_00_N238
	"00-N240",		/// VOX_00_N240
	"00-N239",		/// VOX_00_N239
	"00-N241",		/// VOX_00_N241
	"00-N243",		/// VOX_00_N243
	"00-N245",		/// VOX_00_N245
	"00-N247",		/// VOX_00_N247
	"00-N248",		/// VOX_00_N248
	"00-N249",		/// VOX_00_N249
	"00-N250",		/// VOX_00_N250
	"00-N251",		/// VOX_00_N251
	"00-N252",		/// VOX_00_N252
	"00-N254",		/// VOX_00_N254
	"00-N255",		/// VOX_00_N255
	"38-N000",		/// VOX_38_N000
	"38-N002",		/// VOX_38_N002
	"38-N006",		/// VOX_38_N006
	"40-N000",		/// VOX_40_N000
	"41-N000",		/// VOX_41_N000
	"41-N002",		/// VOX_41_N002
	"41-N004",		/// VOX_41_N004
	"41-N006",		/// VOX_41_N006
	"43-N000",		/// VOX_43_N000
	"01-N000",		/// VOX_01_N000
	"01-N002",		/// VOX_01_N002
	"01-N004",		/// VOX_01_N004
	"01-N006",		/// VOX_01_N006
	"01-N008",		/// VOX_01_N008
	"01-N010",		/// VOX_01_N010
	"01-N005",		/// VOX_01_N005
	"01-N007",		/// VOX_01_N007
	"01-N009",		/// VOX_01_N009
	"01-N011",		/// VOX_01_N011
	"01-N020",		/// VOX_01_N020
	"01-N022",		/// VOX_01_N022
	"01-N024",		/// VOX_01_N024
	"01-N026",		/// VOX_01_N026
	"01-N027",		/// VOX_01_N027
	"01-N032",		/// VOX_01_N032
	"01-N034",		/// VOX_01_N034
	"01-N036",		/// VOX_01_N036
	"01-N038",		/// VOX_01_N038
	"01-N040",		/// VOX_01_N040
	"01-N054",		/// VOX_01_N054
	"01-N055",		/// VOX_01_N055
	"01-N064",		/// VOX_01_N064
	"01-N066",		/// VOX_01_N066
	"01-N068",		/// VOX_01_N068
	"01-N070",		/// VOX_01_N070
	"01-N072",		/// VOX_01_N072
	"01-N074",		/// VOX_01_N074
	"01-N076",		/// VOX_01_N076
	"01-N086",		/// VOX_01_N086
	"01-N088",		/// VOX_01_N088
	"01-N090",		/// VOX_01_N090
	"01-N100",		/// VOX_01_N100
	"01-N102",		/// VOX_01_N102
	"01-N114",		/// VOX_01_N114
	"01-N116",		/// VOX_01_N116
	"01-N128",		/// VOX_01_N128
	"01-N130",		/// VOX_01_N130
	"01-N132",		/// VOX_01_N132
	"01-N134",		/// VOX_01_N134
	"01-N136",		/// VOX_01_N136
	"01-N144",		/// VOX_01_N144
	"01-N156",		/// VOX_01_N156
	"01-N158",		/// VOX_01_N158
	"01-N160",		/// VOX_01_N160
	"01-N162",		/// VOX_01_N162
	"01-N164",		/// VOX_01_N164
	"01-N174",		/// VOX_01_N174
	"01-N176",		/// VOX_01_N176
	"01-N178",		/// VOX_01_N178
	"01-N180",		/// VOX_01_N180
	"01-N192",		/// VOX_01_N192
	"01-N194",		/// VOX_01_N194
	"01-N196",		/// VOX_01_N196
	"01-N208",		/// VOX_01_N208
	"01-N210",		/// VOX_01_N210
	"01-N212",		/// VOX_01_N212
	"01-N228",		/// VOX_01_N228
	"01-N230",		/// VOX_01_N230
	"01-N232",		/// VOX_01_N232
	"01-N233",		/// VOX_01_N233
	"01-N227",		/// VOX_01_N227
	"01-N229",		/// VOX_01_N229
	"01-N231",		/// VOX_01_N231
	"01-N234",		/// VOX_01_N234
	"01-N256",		/// VOX_01_N256
	"01-N258",		/// VOX_01_N258
	"01-N260",		/// VOX_01_N260
	"01-N262",		/// VOX_01_N262
	"01-N264",		/// VOX_01_N264
	"01-N266",		/// VOX_01_N266
	"01-N268",		/// VOX_01_N268
	"01-N270",		/// VOX_01_N270
	"01-N284",		/// VOX_01_N284
	"01-N286",		/// VOX_01_N286
	"10-N032",		/// VOX_10_N032
	"10-N034",		/// VOX_10_N034
	"10-N036",		/// VOX_10_N036
	"10-N038",		/// VOX_10_N038
	"10-N040",		/// VOX_10_N040
	"10-N042",		/// VOX_10_N042
	"10-N044",		/// VOX_10_N044
	"10-N046",		/// VOX_10_N046
	"44-N000",		/// VOX_44_N000
	"36-N000",		/// VOX_36_N000
	"36-N002",		/// VOX_36_N002
	"36-N004",		/// VOX_36_N004
	"36-N008",		/// VOX_36_N008
	"37-N000",		/// VOX_37_N000
	"37-N002",		/// VOX_37_N002
	"38-N004",		/// VOX_38_N004
	"38-N008",		/// VOX_38_N008
	"38-N010",		/// VOX_38_N010
	"38-N012",		/// VOX_38_N012
	"38-N014",		/// VOX_38_N014
	"38-N016",		/// VOX_38_N016
	"38-N018",		/// VOX_38_N018
	"38-N020",		/// VOX_38_N020
	"38-N022",		/// VOX_38_N022
	"38-N024",		/// VOX_38_N024
	"38-N026",		/// VOX_38_N026
	"38-N028",		/// VOX_38_N028
	"39-N000",		/// VOX_39_N000
	"47-N000",		/// VOX_47_N000
	"00-I020",		/// VOX_INCOMING_TRANSMISSION
	"00-I500",		/// VOX_OBJECTIVE_COMPLETE
	"00-I502",		/// VOX_FINAL_OBJECTIVE_COMPLETE
	"00-I504",		/// VOX_MOBILE_WAR_FACTORY_DEPLOYED
	"00-N400",		/// VOX_00_N400
	"00-N402",		/// VOX_00_N402
	"00-N404",		/// VOX_00_N404
	"00-N406",		/// VOX_00_N406
	"00-N408",		/// VOX_00_N408
	"00-N410",		/// VOX_00_N410
	"00-N412",		/// VOX_00_N412
	"00-N414",		/// VOX_00_N414
	"00-N416",		/// VOX_00_N416
	"00-N418",		/// VOX_00_N418
	"00-N420",		/// VOX_00_N420
	"00-N422",		/// VOX_00_N422
	"00-N424",		/// VOX_00_N424
	"00-N426",		/// VOX_00_N426
	"00-N428",		/// VOX_00_N428
	"00-N430",		/// VOX_00_N430
	"00-N432",		/// VOX_00_N432
	"00-N434",		/// VOX_00_N434
	"00-N436",		/// VOX_00_N436
	"00-N438",		/// VOX_00_N438
	"00-N440",		/// VOX_00_N440
	"00-N442",		/// VOX_00_N442
	"00-N444",		/// VOX_00_N444
	"00-N446",		/// VOX_00_N446
	"00-N448",		/// VOX_00_N448
	"00-N450",		/// VOX_00_N450
	"00-N452",		/// VOX_00_N452
	"00-N454",		/// VOX_00_N454
	"00-N456",		/// VOX_00_N456
	"00-N458",		/// VOX_00_N458
	"00-N460",		/// VOX_00_N460
	"00-N462",		/// VOX_00_N462
	"00-N464",		/// VOX_00_N464
	"00-N466",		/// VOX_00_N466
	"00-N468",		/// VOX_00_N468
	"00-N470",		/// VOX_00_N470
	"00-N472",		/// VOX_00_N472
	"00-N474",		/// VOX_00_N474
	"00-N478",		/// VOX_00_N478
	"00-N479",		/// VOX_00_N479
	"00-N480",		/// VOX_00_N480
	"00-N482",		/// VOX_00_N482
	"00-N484",		/// VOX_00_N484
	"00-N486",		/// VOX_00_N486
	"00-N488",		/// VOX_00_N488
	"00-N490",		/// VOX_00_N490
	"00-N492",		/// VOX_00_N492
	"00-N494",		/// VOX_00_N494
	"00-N496",		/// VOX_00_N496
	"00-N498",		/// VOX_00_N498
	"00-N500",		/// VOX_00_N500
	"00-N502",		/// VOX_00_N502
	"00-N504",		/// VOX_00_N504
	"00-N506",		/// VOX_00_N506
	"00-N508",		/// VOX_00_N508
	"00-N510",		/// VOX_00_N510
	"01-N400",		/// VOX_01_N400
	"01-N402",		/// VOX_01_N402
	"01-N404",		/// VOX_01_N404
	"01-N406",		/// VOX_01_N406
	"01-N408",		/// VOX_01_N408
	"01-N410",		/// VOX_01_N410
	"01-N412",		/// VOX_01_N412
	"01-N414",		/// VOX_01_N414
	"01-N416",		/// VOX_01_N416
	"01-N418",		/// VOX_01_N418
	"01-N420",		/// VOX_01_N420
	"01-N422",		/// VOX_01_N422
	"01-N424",		/// VOX_01_N424
	"01-N426",		/// VOX_01_N426
	"01-N428",		/// VOX_01_N428
	"01-N430",		/// VOX_01_N430
	"01-N432",		/// VOX_01_N432
	"01-N434",		/// VOX_01_N434
	"01-N436",		/// VOX_01_N436
	"01-N438",		/// VOX_01_N438
	"01-N440",		/// VOX_01_N440
	"01-N442",		/// VOX_01_N442
	"01-N444",		/// VOX_01_N444
	"01-N446",		/// VOX_01_N446
	"01-N448",		/// VOX_01_N448
	"01-N450",		/// VOX_01_N450
	"01-N452",		/// VOX_01_N452
	"99-N454",		/// VOX_99_N454
	"99-N456",		/// VOX_99_N456
	"99-N458",		/// VOX_99_N458
	"99-N460",		/// VOX_99_N460
	"01-N462",		/// VOX_01_N462
	"99-N464",		/// VOX_99_N464
	"99-N466",		/// VOX_99_N466
	"01-N468",		/// VOX_01_N468
	"01-N470",		/// VOX_01_N470
	"01-N472",		/// VOX_01_N472
	"01-N474",		/// VOX_01_N474
	"01-N476",		/// VOX_01_N476
	"01-N478",		/// VOX_01_N478
	"19-N100",		/// VOX_19_N100
	"19-N102",		/// VOX_19_N102
	"38-N100",		/// VOX_38_N100
	"38-N102",		/// VOX_38_N102
	"38-N104",		/// VOX_38_N104
	"38-N106",		/// VOX_38_N106
	"38-N108",		/// VOX_38_N108
	"38-N110",		/// VOX_38_N110
	"38-N112",		/// VOX_38_N112
	"38-N114",		/// VOX_38_N114
	"38-N116",		/// VOX_38_N116
	"38-N118",		/// VOX_38_N118
	"38-N120",		/// VOX_38_N120
	"38-N122",		/// VOX_38_N122
	"38-N124",		/// VOX_38_N124
	"38-N126",		/// VOX_38_N126
	"38-N128",		/// VOX_38_N128
	"38-N130",		/// VOX_38_N130
	"38-N132",		/// VOX_38_N132
	"38-N134",		/// VOX_38_N134
	"38-N136",		/// VOX_38_N136
	"38-N138",		/// VOX_38_N138
	"38-N140",		/// VOX_38_N140
	"38-N142",		/// VOX_38_N142
	"38-N144",		/// VOX_38_N144
	"38-N146",		/// VOX_38_N146
	"38-N148",		/// VOX_38_N148
	"38-N150",		/// VOX_38_N150
	"38-N152",		/// VOX_38_N152
	"38-N154",		/// VOX_38_N154
	"38-N156",		/// VOX_38_N156
	"52-N000",		/// VOX_52_N000
	"52-N002",		/// VOX_52_N002
	"52-N004",		/// VOX_52_N004
	"54-N000",		/// VOX_54_N000
	"54-N002",		/// VOX_54_N002
	"54-N004",		/// VOX_54_N004
	"54-N006",		/// VOX_54_N006
	"54-N008",		/// VOX_54_N008
	"54-N010",		/// VOX_54_N010
	"54-N012",		/// VOX_54_N012
	"54-N014",		/// VOX_54_N014
	"54-N016",		/// VOX_54_N016
	"54-N018",		/// VOX_54_N018
	"54-N020",		/// VOX_54_N020
	"55-N000",		/// VOX_55_N000
	"55-N002",		/// VOX_55_N002
	"55-N004",		/// VOX_55_N004
	"55-N006",		/// VOX_55_N006
	"55-N008",		/// VOX_55_N008
	"55-N010",		/// VOX_55_N010
	"55-N012",		/// VOX_55_N012
	"55-N014",		/// VOX_55_N014
	"55-N016",		/// VOX_55_N016
	"55-N018",		/// VOX_55_N018
	"55-N020",		/// VOX_55_N020
	"55-N022",		/// VOX_55_N022
	"55-N024",		/// VOX_55_N024
	"55-N026",		/// VOX_55_N026
	"55-N028",		/// VOX_55_N028
	"55-N030",		/// VOX_55_N030
	"55-N032",		/// VOX_55_N032
	"55-N034",		/// VOX_55_N034
	"55-N036",		/// VOX_55_N036
	"55-N038",		/// VOX_55_N038
	"55-N040",		/// VOX_55_N040
	"55-N042",		/// VOX_55_N042
	"55-N044",		/// VOX_55_N044
	"56-N000",		/// VOX_56_N000
	"56-N002",		/// VOX_56_N002
	"56-N004",		/// VOX_56_N004
	"56-N006",		/// VOX_56_N006
	"56-N008",		/// VOX_56_N008
	"56-N010",		/// VOX_56_N010
	"56-N012",		/// VOX_56_N012
	"56-N014",		/// VOX_56_N014
	"56-N016",		/// VOX_56_N016
	"56-N018",		/// VOX_56_N018
	"56-N020",		/// VOX_56_N020
	"57-N100",		/// VOX_57_N100
	"57-N102",		/// VOX_57_N102
	"57-N104",		/// VOX_57_N104
	"57-N106",		/// VOX_57_N106
	"57-N108",		/// VOX_57_N108
	"57-N110",		/// VOX_57_N110
	"57-N112",		/// VOX_57_N112
	"57-N114",		/// VOX_57_N114
	"57-N116",		/// VOX_57_N116
	"57-N118",		/// VOX_57_N118
	"57-N120",		/// VOX_57_N120
	"57-N122",		/// VOX_57_N122
	"57-N124",		/// VOX_57_N124
	"58-N100",		/// VOX_58_N100
	"58-N102",		/// VOX_58_N102
	"58-N104",		/// VOX_58_N104
	"58-N106",		/// VOX_58_N106
	"58-N108",		/// VOX_58_N108
	"58-N110",		/// VOX_58_N110
	"58-N112",		/// VOX_58_N112
	"58-N114",		/// VOX_58_N114
	"58-N116",		/// VOX_58_N116
	"58-N118",		/// VOX_58_N118
	"58-N120",		/// VOX_58_N120
	"58-N122",		/// VOX_58_N122
	"58-N124",		/// VOX_58_N124
	"58-N126",		/// VOX_58_N126
	"58-N128",		/// VOX_58_N128
	"58-N130",		/// VOX_58_N130
	"58-N132",		/// VOX_58_N132
	"58-N134",		/// VOX_58_N134
	"58-N136",		/// VOX_58_N136
	"58-N138",		/// VOX_58_N138
	"58-N140",		/// VOX_58_N140
	"58-N142",		/// VOX_58_N142
	"59-N100",		/// VOX_59_N100
	"59-N102",		/// VOX_59_N102
	"59-N104",		/// VOX_59_N104
	"61-N000",		/// VOX_61_N000
	"61-N002",		/// VOX_61_N002
	"61-N004",		/// VOX_61_N004
	"61-N006",		/// VOX_61_N006
	"61-N008",		/// VOX_61_N008
	"61-N010",		/// VOX_61_N010
	"61-N012",		/// VOX_61_N012
	"22-N100",		/// VOX_22_N100
	"22-N102",		/// VOX_22_N102
	"22-N104",		/// VOX_22_N104
	"22-N106",		/// VOX_22_N106
	"22-N108",		/// VOX_22_N108
	"22-N110",		/// VOX_22_N110
	"22-N112",		/// VOX_22_N112
	"22-N114",		/// VOX_22_N114
	"22-N116",		/// VOX_22_N116
	"22-N118",		/// VOX_22_N118
	"22-N120",		/// VOX_22_N120
	"71-N000",		/// VOX_71_N000
	"71-N100",		/// VOX_71_N100
	"71-N102",		/// VOX_71_N102
	"71-N104",		/// VOX_71_N104
	"71-N106",		/// VOX_71_N106
	"71-N108",		/// VOX_71_N108
	"71-N110",		/// VOX_71_N110
	"71-N112",		/// VOX_71_N112
	"71-N114",		/// VOX_71_N114
	"71-N116",		/// VOX_71_N116
	"71-N118",		/// VOX_71_N118
	"71-N120",		/// VOX_71_N120
	"71-N122",		/// VOX_71_N122
	"71-N124",		/// VOX_71_N124
	"71-N126",		/// VOX_71_N126
	"71-N128",		/// VOX_71_N128
	"71-N130",		/// VOX_71_N130
	"71-N132",		/// VOX_71_N132
	"71-N134",		/// VOX_71_N134
	"71-N136",		/// VOX_71_N136
	"00-I506",		/// VOX_DROP_PODS_READY
	"62-N000",		/// VOX_62_N000
	"62-N002",		/// VOX_62_N002
	"62-N004",		/// VOX_62_N004
	"62-N006",		/// VOX_62_N006
	"62-N008",		/// VOX_62_N008
	"62-N010",		/// VOX_62_N010
	"62-N012",		/// VOX_62_N012
};

namespace {

char const * const BuiltinSpeechNames[VOX_COUNT] = {
	"EVA_MissionAccomplished",
	"EVA_MissionFailed",
	"EVA_UnableToComply",
	"EVA_ConstructionComplete",
	"EVA_UnitReady",
	"EVA_NewConstructionOptions",
	"EVA_CannotDeployHere",
	"EVA_GDIStructureDestroyed",
	"EVA_InsufficientFunds",
	"EVA_BattleControlOffline",
	"EVA_ReinforcementsHaveArrived",
	"EVA_Canceled",
	"EVA_Building",
	"EVA_LowPower",
	"EVA_BaseUnderAttack",
	"EVA_PrimaryBuildingSet",
	"EVA_UnitLost",
	"EVA_SelectTarget",
	"EVA_SilosNeeded",
	"EVA_OnHold",
	"EVA_Repairing",
	"EVA_Training",
	"EVA_UnitArmorUpgraded",
	"EVA_UnitFirepowerUpgraded",
	"EVA_UnitSpeedUpgraded",
	"EVA_UnitRepaired",
	"EVA_StructureSold",
	"EVA_HarvesterUnderAttack",
	"EVA_CloakedUnitDetected",
	"EVA_SubterraneanUnitDetected",
	"EVA_20MinutesRemaining",
	"EVA_10MinutesRemaining",
	"EVA_5MinutesRemaining",
	"EVA_4MinutesRemaining",
	"EVA_3MinutesRemaining",
	"EVA_2MinutesRemaining",
	"EVA_1MinuteRemaining",
	"EVA_UnitSold",
	"EVA_BuildingCaptured",
	"EVA_EstablishBattlefieldControl",
	"EVA_IonStormApproaching",
	"EVA_MeteorStormApproaching",
	"EVA_NewTerrainDiscovered",
	"EVA_MissileLaunchDetected",
	"EVA_ChemicalMissileReady",
	"EVA_ClusterMissileReady",
	"EVA_IonCannonReady",
	"EVA_EMPulseCannonReady",
	"EVA_FirestormDefenseReady",
	"EVA_FirestormDefenseOffline",
	"EVA_PrimaryObjectiveAchieved",
	"EVA_SecondaryObjectiveAchieved",
	"EVA_TertiaryObjectiveAchieved",
	"EVA_QuaternaryObjectiveAchieved",
	"EVA_CriticalUnitLost",
	"EVA_CriticalStructureLost",
	"EVA_MutantSuppliesFound",
	"EVA_CommandosEnroute",
	"EVA_BuildingInfiltrated",
	"EVA_TimerStarted",
	"EVA_TimerStopped",
	"EVA_BridgeRepaired",
	"EVA_BaseDefensesOffline",
	"EVA_BuildingOffline",
	"EVA_BuildingOnline",
	"EVA_PlayerResigned",
	"EVA_PlayerDefeated",
	"EVA_YouAreVictorious",
	"EVA_YouHaveLost",
	"EVA_YouHaveResigned",
	"EVA_MutantCommandosAvailable",
	"EVA_AllianceFormed",
	"EVA_AllianceBroken",
	"EVA_OurAllyIsUnderAttack",
	"EVA_Tutorial1",
	"EVA_Tutorial2",
	"EVA_Tutorial3",
	"EVA_Tutorial4",
	"EVA_Tutorial5",
	"EVA_EvaTaunt01",
	"EVA_EvaTaunt02",
	"EVA_EvaTaunt03",
	"EVA_EvaTaunt04",
	"EVA_EvaTaunt05",
	"EVA_EvaTaunt06",
	"EVA_EvaTaunt07",
	"EVA_EvaTaunt08",
	"EVA_EvaTaunt09",
	"EVA_EvaTaunt10",
	"EVA_CabalTaunt01",
	"EVA_CabalTaunt02",
	"EVA_CabalTaunt03",
	"EVA_CabalTaunt04",
	"EVA_CabalTaunt05",
	"EVA_CabalTaunt06",
	"EVA_CabalTaunt07",
	"EVA_CabalTaunt08",
	"EVA_CabalTaunt09",
	"EVA_CabalTaunt10",
	"Mis_GDI01A_SoldierReinforcements",
	"Mis_GDI01A_SoldierItsNodSir",
	"Mis_GDI03A_SoldierLooksLikeTheyTore",
	"Mis_GDI04A_SoldierHereTheyCome",
	"Mis_GDI04A_SoldierIsThereAnyTechLeft",
	"Mis_GDI05A_SoldierTheseCritters",
	"Mis_GDI04A_SoldierCavalryHasArrived",
	"Mis_GDI12A_SoldierOldGDIBaseNear",
	"Mis_GDI11A_SoldierWelcomingCommittee",
	"Mis_NOD05A_SoldierETAOnMCV",
	"Mis_GDI05B_StarkTouchedDown",
	"Mis_GDI05B_StarkNodConverging",
	"Mis_GDI06A_PilotAirstrike",
	"Mis_GDI08A_PilotPickupService",
	"Mis_GDI08A_PilotCanMakeIt1",
	"Mis_GDI08A_PilotCanMakeIt2",
	"Mis_GDI08A_PilotDies",
	"Mis_GDI99A_SoldierSpiritHand",
	"Mis_GDI01A_EvaBuildRefinery",
	"Mis_GDI01A_EvaHarvester",
	"Mis_GDI01A_EvaBuildBarracks",
	"Mis_GDI01A_EvaDestroyAllNod",
	"Mis_GDI02A_EvaCivilianKilled",
	"Mis_GDI02A_EvaSAMsDestroyed",
	"Mis_GDI02A_EvaTransportsEnroute",
	"Mis_GDI02A_EvaCiviliansEvacuated",
	"Mis_GDI03A_EvaSiteSecure",
	"Mis_GDI03A_EvaTechCenterCaptured",
	"Mis_GDI03A_EvaBaseDestroyed",
	"Mis_GDI03B_EvaDestroyBridges",
	"Mis_GDI03B_EvaBridgesDestroyed",
	"Mis_GDI04A_EvaUfoUnderAttack",
	"Mis_GDI04A_EvaUfoDestroyed",
	"Mis_GDI05A_EvaArrayDestroyed",
	"Mis_GDI05A_EvaIncomingTransmission",
	"Mis_GDI05B_EvaTratosEvacuated",
	"Mis_GDI05B_EvaTransportDestroyed",
	"Mis_GDI05B_CabalIntrudersDetected",
	"Mis_GDI05B_CabalProbableObjective",
	"Mis_GDI05B_CabalKillAllPrisoners",
	"Mis_GDI05B_CabalAllForcesConverge",
	"Mis_GDI06A_EvaIonStormApproaching",
	"Mis_GDI06A_EvaIonStormAbating",
	"Mis_GDI06A_EvaAirPowerIneffective",
	"Mis_GDI06A_EvaDamDestroyed",
	"Mis_GDI06A_EvaDamSighted",
	"Mis_GDI06A_CabalRegulatorsOffline",
	"Mis_GDI06A_CabalDamFailing",
	"Mis_GDI06B_EvaSAMsDetected",
	"Mis_GDI06B_EvaSAMsObjective",
	"Mis_GDI06B_EvaSAMsDestroyed",
	"Mis_GDI06B_Eva090",
	"Mis_GDI06B_Eva092",
	"Mis_GDI06B_Eva094",
	"Mis_GDI06B_EvaCommandCenterDestroyed",
	"Mis_GDI06B_EvaInboundNuke",
	"Mis_GDI06B_CabalMainPowerOffline",
	"Mis_GDI06B_CabalMainPowerRestored",
	"Mis_GDI07A_EvaPerimeterDeactivated",
	"Mis_GDI07A_EvaReinforcementsInbound",
	"Mis_GDI08A_EvaBridgeRepaired",
	"Mis_GDI08A_EvaTrainReturningToBase",
	"Mis_GDI08A_EvaReinforcementsEnroute",
	"Mis_GDI08A_EvaCaptureTechCenter",
	"Mis_GDI08A_EvaTrainDisabled",
	"Mis_GDI08A_EvaCrystalsDestroyed",
	"Mis_GDI08A_EvaRogueIonStorm",
	"Mis_GDI08A_EvaPilotReturnToBase",
	"Mis_GDI09A_EvaForceDetected",
	"Mis_GDI09A_EvaMutantLost",
	"Mis_GDI09A_EvaAirstrikeReady",
	"Mis_GDI09A_EvaTransportsInbound",
	"Mis_GDI09B_EvaSupplyBaseDestroyed",
	"Mis_GDI09B_EvaMutantsToPowerGrid",
	"Mis_GDI09C_EvaC4Planted",
	"Mis_GDI09C_EvaGhostStalkerTerminated",
	"Mis_GDI09D_EvaMissileComplexDestroyed",
	"Mis_GDI09D_EvaTiberiumMissileInbound",
	"Mis_GDI09D_EvaStormDisablesFighters",
	"Mis_GDI10A_EvaMutantsDetected",
	"Mis_GDI10A_EvaFighterProdFacLocated",
	"Mis_GDI10A_EvaFighterProdFacLDestroyed",
	"Mis_GDI10B_Eva224",
	"Mis_GDI10B_Eva226",
	"Mis_GDI10B_Eva228",
	"Mis_GDI11A_EvaKodiakUnderAttack",
	"Mis_GDI11A_EvaStormAbating",
	"Mis_GDI11A_EvaKodiakDestroyed",
	"Mis_GDI11A_EvaKodiakCritical",
	"Mis_GDI11A_EvaEyeOfTheStorm",
	"Mis_GDI11A_EvaLifeformDetected",
	"Mis_GDI11A_EvaReenteringStorm",
	"Mis_GDI12A_EvaClearZoneForMCV",
	"Mis_GDI12A_EvaPhiladelphiaInRange",
	"Mis_GDI12A_EvaLifeformDetected",
	"Mis_GDI12A_EvaTiberiumMissileLaunched",
	"Mis_GDI12A_EvaICBMsDestroyed",
	"Mis_GDI12A_EvaICBMsBriefing1",
	"Mis_GDI12A_EvaICBMsBriefing2",
	"Mis_GDI12A_EvaCityUnderAttack",
	"Mis_NOD01A_SoldierMoveIt",
	"Mis_NOD01A_SoldierTiberiumIsLethal",
	"Mis_NOD01A_SoldierLaserTurrets",
	"Mis_NOD02A_SoldierSpiritHand",
	"Mis_NOD03A_SoldierStandAndIdentify",
	"Mis_NOD03A_SoldierSoundTheAlarm",
	"Mis_NOD03A_SoldierPostTK421",
	"Mis_NOD03B_SoldierInterrupted",
	"Mis_NOD12B_ChameleonSpy",
	"Mis_NOD01A_CabalHarvestTiberium",
	"Mis_NOD01A_CabalDestroyEliteGuard",
	"Mis_NOD01A_CabalBuildRefinery",
	"Mis_NOD01A_CabalEstablishingControl",
	"Mis_NOD01A_CabalControlEstablished",
	"Mis_NOD01A_CabalPowerLow",
	"Mis_NOD01A_CabalPerimeterBreached",
	"Mis_NOD01A_CabalToBuildOrTrain",
	"Mis_NOD01A_CabalTiberiumIsHazardous",
	"Mis_NOD01A_CabalToRepairStructure",
	"Mis_NOD02A_CabalCaptureTVStation",
	"Mis_NOD02A_CabalToRepairBridge",
	"Mis_NOD02A_CabalDestroyRemainderGuard",
	"Mis_NOD02A_CabalToCaptureBuilding",
	"Mis_NOD02A_CabalToDeployVehicle",
	"Mis_NOD03A_CabalMoveToOpenArea",
	"Mis_NOD03A_CabalLocatePyramid",
	"Mis_NOD03A_CabalCaptureHassan",
	"Mis_NOD03A_CabalCaptureTowers",
	"Mis_NOD03A_CabalMCVArrived",
	"Mis_NOD04B_CabalLightningRods",
	"Mis_NOD04B_CabalUseThem",
	"Mis_NOD05A_CabalGDIBaseOperational",
	"Mis_NOD05A_CabalTacitusAcquired",
	"Mis_NOD05A_CabalLifeformDetected",
	"Mis_NOD05A_CabalMutantVerminDetected",
	"Mis_NOD05A_CabalDropshipDetected",
	"Mis_NOD05A_CabalTrainDeparting",
	"Mis_NOD05A_CabalStopTrain",
	"Mis_NOD06A_CabalProtectEngineers",
	"Mis_NOD06A_CabalCongratulations",
	"Mis_NOD06A_CabalAPCToGDIBase",
	"Mis_NOD06B_CabalPlayerDetected",
	"Mis_NOD06B_CabalPreventEvacuation",
	"Mis_NOD06C_CabalTransportDetected",
	"Mis_NOD06C_CabalMutantDetected",
	"Mis_NOD07A_CabalMutantsLocated",
	"Mis_NOD07A_CabalTunnelSecured",
	"Mis_NOD07A_CabalResearchFacLocated",
	"Mis_NOD07A_CabalResearchFacDestroyed",
	"Mis_NOD07A_CabalBiotoxinsApproaching",
	"Mis_NOD07B_CabalBiotoxinsLocated",
	"Mis_NOD08A_CabalTrainArrivingOutpost",
	"Mis_NOD08A_CabalTrainArrivingMainPrison",
	"Mis_NOD08A_CabalTransportArrived",
	"Mis_NOD08A_CabalTransportLost",
	"Mis_NOD08A_CabalTransportDetected",
	"Mis_NOD09A_CabalUseCreature",
	"Mis_NOD09A_CabalTiberiumMissileReady",
	"Mis_NOD09A_CabalProtectConYard",
	"Mis_NOD09A_CabalBuildWasteFacility",
	"Mis_NOD09B_CabalConvoyTruckLost",
	"Mis_NOD09B_CabalTiberiumMissileReady",
	"Mis_NOD09B_CabalConvoyInbound",
	"Mis_NOD10A_CabalStealthIsKey",
	"Mis_NOD10A_CabalSpyLost",
	"Mis_NOD10A_CabalCommCenterInfiltrated",
	"Mis_NOD11A_CabalConvoySighted",
	"Mis_NOD11A_CabalMcNeilKilled",
	"Mis_NOD11A_CabalMcNeilCaptured",
	"Mis_NOD11A_CabalProdFacDestroyed",
	"Mis_NOD11A_CabalIfHeDetectsTrap",
	"Mis_NOD11A_CabalStopMcNeilEscape",
	"Mis_NOD11A_CabalToxinSoldiersLost",
	"Mis_NOD11A_CabalMcNeilEscaped",
	"Mis_NOD12A_CabalOrbit1Complete",
	"Mis_NOD12A_CabalOrbit2Complete",
	"Mis_NOD12A_CabalOrbit3CompleteYouFail",
	"Mis_NOD12A_CabalPerimeterDeactivated",
	"Mis_NOD12A_CabalICBMLost",
	"Mis_NOD12A_CabalICBMUnderAttack",
	"Mis_NOD12A_CabalIonCannonFiring",
	"Mis_NOD12A_CabalIonCannonIsOurs",
	"Mis_NOD12B_CabalSpyKilled",
	"Mis_NOD12B_CabalProceedToEvac",
	"Mis_GDI05B_UmagonBriefing1A",
	"Mis_GDI05B_UmagonBriefing1B",
	"Mis_GDI05B_UmagonBriefing2",
	"Mis_GDI05B_UmagonSoMuchForSublety",
	"Mis_GDI05B_UmagonTratosKilled",
	"Mis_GDI05B_UmagonGetTratosToTransport",
	"Mis_GDI05B_UmagonOurWorkIsDone",
	"Mis_GDI10A_UmagonTheySeenUs",
	"Mis_GDI09A_PilotWaitingForArrival",
	"Mis_GDI09B_MutantTrainToPowerGrid",
	"Mis_GDI09B_MutantWhatAnOpportunity",
	"Mis_GDI09C_MutantSomethingIsWrong",
	"Mis_NOD06A_MutantGDIKidnappedTratos",
	"Mis_GDI09A_MutantFemaleThanks",
	"Mis_GDI09A_MutantFemaleTheyMayBeOntoUs",
	"Mis_NOD01A_SoldierWeNeedMoreMen",
	"Mis_NOD02A_SoldierBlowTheBridge",
	"Mis_NOD03A_SoldierHassanIsEscaping",
	"Mis_NOD03A_SoldierHassanCaptured",
	"Mis_NOD04B_SoldierOldStockpile",
	"Mis_NOD07A_SoldierMutantsTurned",
	"Mis_NOD07A_SoldierTheyAreEverywhere",
	"Mis_NOD08A_SoldierSlavikToConvoyPoint",
	"Mis_NOD08A_SoldierTakePoint",
	"Mis_NOD08A_SoldierGladToSee",
	"Mis_NOD08A_SoldierOxannaIsEast",
	"Mis_NOD08A_SoldierWeakIce",
	"Mis_NOD03B_RebelCommander",
	"Mis_NOD11A_Civilian",
	"EVA_IncomingTransmission",
	"EVA_ObjectiveComplete",
	"EVA_FinalObjectiveComplete",
	"EVA_UnableToComplyMobileWarDeployed",
	"Mis_FSGDI01_EvaKodiakLocated",
	"Mis_FSGDI01_EvaTacitusAcquired",
	"Mis_FSGDI01_EvaTacitusLost",
	"Mis_FSGDI01_EvaTacitusFound",
	"Mis_FSGDI01_EvaTacitusCaptured",
	"Mis_FSGDI02_EvaFindAndEvacCivilians",
	"Mis_FSGDI02_EvaMaintainAllFactories",
	"Mis_FSGDI02_EvaEscortCivilians",
	"Mis_FSGDI03_EvaHumanLeaderNeutralized",
	"Mis_FSGDI03_EvaMutantLeaderNeutralized",
	"Mis_FSGDI03_EvaFoodCenterUnderAttack",
	"Mis_FSGDI03_EvaFoodCenterDestroyed",
	"Mis_FSGDI03_EvaWaterPurifierUnderAttack",
	"Mis_FSGDI03_EvaWaterPurifierDestroyed",
	"Mis_FSGDI03_EvaBriefing1",
	"Mis_FSGDI03_EvaBriefing2",
	"Mis_FSGDI03_EvaRiotLeaderNeutralized",
	"Mis_FSGDI03_EvaRiotLeader1Neutralized",
	"Mis_FSGDI03_EvaRiotLeader2Neutralized",
	"Mis_FSGDI03_EvaRiotLeader3Neutralized",
	"Mis_FSGDI03_EvaRiotLeader4Neutralized",
	"Mis_FSGDI03_EvaAllLeadersNeutralized",
	"Mis_FSGDI04_EvaEnemyReinforcements",
	"Mis_FSGDI04_EvaDestroyTwoBridges",
	"Mis_FSGDI04_EvaDisableCabalDefenses",
	"Mis_FSGDI04_EvaCaptureCabalCore",
	"Mis_FSGDI06_EvaOutpostLocated",
	"Mis_FSGDI06_EvaDestroyCabalForces",
	"Mis_FSGDI06_EvaEvacDrBoudreau",
	"Mis_FSGDI07_EvaGDIBaseDueEast",
	"Mis_FSGDI07_EvaProceedWithCaution",
	"Mis_FSGDI07_EvaInformVillages",
	"Mis_FSGDI07_EvaVillageWarned",
	"Mis_FSGDI07_EvaAllVillagesWarned",
	"Mis_FSGDI07_EvaCabalHasBegunOp",
	"Mis_FSGDI07_EvaWeLostContactWithBase",
	"Mis_FSGDI07_EvaGDIBaseUnderSiege",
	"Mis_FSGDI07_EvaWarnCivilianEnclaves",
	"Mis_FSGDI07_EvaWarnTwoCivOutposts",
	"Mis_FSGDI07_EvaWarnFinalVillage",
	"Mis_FSGDI07_EvaWarnTrondheim",
	"Mis_FSGDI07_EvaDestroyCabalForces",
	"Mis_FSGDI08_EvaCyborgIntroduced",
	"Mis_FSGDI08_EvaDeliverCyborgShort",
	"Mis_FSGDI08_EvaDestroyCyborgPlant",
	"Mis_FSGDI08_EvaDeliverCyborgLong",
	"Mis_FSGDI08_EvaAnotherArray",
	"Mis_FSGDI08_EvaDeliverCyborg2",
	"Mis_FSNOD07_EvaMultiMissilesDetected",
	"Mis_FSNOD08_EvaDestroyCabalHarvesters",
	"Mis_FS09_EvaControlStationCaptured",
	"Mis_FS09_EvaControlStationsBrief1",
	"Mis_FS09_EvaControlStationsBrief2",
	"Mis_FSGDI04_EvaDestroyEnemyBridges",
	"Mis_FSGDI04_EvaLocateTechnicians",
	"Mis_FSGDI04_EvaTechnicianLocation",
	"Mis_FSGDI04_EvaCABALOnline",
	"Mis_FSGDI05_CabalKillCultLeader",
	"Mis_FSGDI05_CabalGhostStalkerKilled",
	"Mis_FSGDI05_CabalJuggernautDestroyed",
	"Mis_FSGDI05_CabalFindTemple",
	"Mis_FSGDI08_CabalCyborgReplicationError",
	"Mis_FSGDI08_CabalSystemReset",
	"Mis_FSNOD02_CabalGDIPatrolNear",
	"Mis_FSNOD02_CabalTiberiumLifeform",
	"Mis_FSNOD02_CabalPlayerDetected",
	"Mis_FSNOD02_CabalRemainHidden",
	"Mis_FSNOD02_CabalDestroyCivStructures",
	"Mis_FSNOD02_CabalEliminateLife",
	"Mis_FSNOD02_CabalCaptureCivilians",
	"Mis_FSNOD02_CabalBaitLifeforms",
	"Mis_FSNOD02_CabalLeaveLifeforms",
	"Mis_FSNOD02_CabalLifeformToSettlements",
	"Mis_FSNOD02_CabalStagingPoint",
	"Mis_FSNOD02_CabalGDICannotReach",
	"Mis_FSNOD04_CabalOutpostLocated",
	"Mis_FSNOD04_CabalTacitusFound",
	"Mis_FSNOD04_CabalTacitusSafe",
	"Mis_FSNOD04_CabalExterminateMutants",
	"Mis_FSNOD04_CabalLocateOutpost",
	"Mis_FSNOD04_CabalFindTruck",
	"Mis_FSNOD04_CabalEliminateMutants",
	"Mis_FSNOD05_CabalTaunt",
	"Mis_FS_CabalYouDare",
	"Mis_FS_CabalSuperiorIntelligence",
	"Mis_FS_CabalByTheWay",
	"Mis_FS_CabalLaugh",
	"Mis_FSNOD07_CabalFirestormProtocol",
	"Mis_FS09_CabalDefenderProtocol",
	"Mis_FS09_CabalMiscalculation",
	"Mis_FSNOD_CabalYouAmuseMe",
	"Mis_FSNOD03_CabalSAMsDestroyed",
	"Mis_FSNOD03_CabalTratosEscaping",
	"Mis_FSNOD03_CabalYouFail",
	"Mis_FSNOD03_CabalArraysDestroyed",
	"Mis_FSNOD03_CabalCapturePowerPlants",
	"Mis_FSGDI01_GDIEngineer",
	"Mis_FSNOD06_NodEngineer",
	"Mis_FSGDI01_NodSomethingCrashed",
	"Mis_FSGDI01_NodFindsTacitus",
	"Mis_FSGDI01_NodFallBack",
	"Mis_FSNOD01_NodCABALCore1",
	"Mis_FSNOD01_NodSpotted",
	"Mis_FSNOD01_NodGDINearby",
	"Mis_FSNOD01_NodCABALCore2",
	"Mis_FSNOD01_NodCABALCore3",
	"Mis_FSNOD04_NodHeavyPoisoning",
	"Mis_FSNOD05_NodFindAirfield",
	"Mis_FSNOD05_NodMontaukEnroute",
	"Mis_FSNOD05_Montauk",
	"Mis_FSNOD06_NodCreateDistraction",
	"Mis_FSNOD06_NodIBetIf",
	"Mis_FSNOD06_NodHurryIntoRadar",
	"Mis_FSNOD07_NodEnemyRouted",
	"Mis_FSNOD07_NodItsATrick",
	"Mis_FSNOD07_NodRemoteSubstation",
	"Mis_FSNOD07_NodReinforcements",
	"Mis_FSNOD08_NodHelpCivilians",
	"Mis_FSNOD08_NodOnceSafe",
	"Mis_FSNOD08_NodAdditionalFunding",
	"Mis_FSNOD08_NodForgetCivilians",
	"Mis_FSNOD08_NodShouldBeEasy",
	"Mis_FSNOD08_NodGetThoseHarvesters",
	"Mis_FSNOD09_NodGDIUploading",
	"Mis_FSNOD09_NodCodeReceived",
	"Mis_FSNOD09_NodFirestormOffline",
	"Mis_FSNOD09_NodCodeFragment",
	"Mis_FSGDI05_JebWelcome",
	"Mis_FSGDI05_JebOffersBeverage",
	"Mis_FSGDI05_JebAlerted",
	"Mis_FSGDI05_ValdezNoTacitusHere",
	"Mis_FSGDI05_ValdezNothingHereEither",
	"Mis_FSGDI05_ValdezGotIt",
	"Mis_FSGDI05_ValdezNothingInHere",
	"Mis_FSGDI05_ValdezHieroglyphics",
	"Mis_FSGDI05_ValdezTempleOfTime",
	"Mis_FSGDI05_ValdezTempleOfThunder",
	"Mis_FSGDI05_ValdezTempleOfTacitus",
	"Mis_FSGDI05_ValdezCommand",
	"Mis_FSGDI05_ValdezBlueTiberium",
	"Mis_FSGDI05_ValdezBlastAPath",
	"Mis_FSGDI02_CivilianPlea1",
	"Mis_FSGDI02_CivilianPlea2",
	"Mis_FSGDI02_CivilianPlea3",
	"Mis_FSGDI02_CivilianPlea4",
	"Mis_FSGDI02_CivilianPlea5",
	"Mis_FSGDI02_CivilianPlea6",
	"Mis_FSGDI03_Civilian1",
	"Mis_FSGDI03_Civilian2",
	"Mis_FSGDI03_Civilian3",
	"Mis_FSGDI03_Priest",
	"Mis_FSGDI03_Civilian4",
	"Mis_FSGDI07_Civilian1",
	"Mis_FSGDI07_Civilian2",
	"Mis_FSGDI07_Mayor",
	"Mis_FSNOD02_Civilian1",
	"Mis_FSNOD02_Civilian2",
	"Mis_FSNOD02_Civilian3",
	"Mis_FSNOD02_Civilian4",
	"Mis_FSNOD02_Civilian5",
	"Mis_FSNOD02_Civilian6",
	"Mis_FSNOD08_CivilianPlea",
	"Mis_FSNOD08_CivilianThanks",
	"Mis_FSGDI04_Technician",
	"Mis_FSGDI03_CivilianLeader1",
	"Mis_FSGDI03_CivilianLeader2",
	"Mis_FSGDI03_CivilianLeader3",
	"Mis_FSGDI07_Civilian3",
	"Mis_FSGDI07_Civilian4",
	"Mis_FSGDI07_CivilianPlea1",
	"Mis_FSGDI07_CivilianPlea2",
	"Mis_FSGDI07_CivilianPlea3",
	"Mis_FSGDI07_CivilianPlea4",
	"Mis_FSGDI07_CivilianPlea5",
	"Mis_FSGDI07_CivilianPlea6",
	"Mis_FSGDI01_Mutant",
	"Mis_FSGDI03_MutantLeaderA1",
	"Mis_FSGDI03_MutantLeaderB1",
	"Mis_FSGDI03_MutantLeaderB2",
	"Mis_FSGDI03_MutantLeaderA2",
	"Mis_FSGDI03_MutantLeaderA3",
	"Mis_FSGDI03_MutantLeaderA4",
	"Mis_FSGDI03_MutantLeaderA5",
	"Mis_FSGDI07_Mutant",
	"Mis_FSNOD04_Mutant",
	"Mis_FSNOD03_Guard1",
	"Mis_FSNOD03_Guard2",
	"Mis_FSNOD03_Guard3",
	"Mis_FSGDI03_CommandNoCasualties",
	"Mis_FSGDI03_CommandStayVigilant",
	"Mis_FSGDI05_CommandTransportSent",
	"Mis_FSGDI05_CommandJuggernautBrief",
	"Mis_FSGDI05_CommandGetToEvac",
	"Mis_FSGDI05_CommandGetToTransport",
	"Mis_FSGDI05_CommandTakeOutLeader",
	"Mis_FSGDI06_CommandProtectDrBoudreau",
	"Mis_FSGDI07_CommanderBaseUnderAttack",
	"Mis_FSGDI07_CommanderWhatInTheWorld",
	"Mis_FSGDI07_CommanderIShouldGo",
	"Mis_FSGDI07_CommanderCABALBastard",
	"Mis_FSGDI07_CommanderCABALPrisoners",
	"Mis_FSGDI07_CommanderArmYourselves",
	"Mis_FSGDI07_CommanderBeWarned",
	"Mis_FSGDI07_CommanderAttentionMutants",
	"Mis_FSGDI07_CommanderEvacTheCity",
	"Mis_FSGDI07_CommanderCiviliansToArms",
	"Mis_FSGDI07_CommanderThisMustBeTheBase",
	"Mis_FSGDI07_CommanderWhatThe",
	"Mis_FSGDI07_CommanderWarnTrondheim",
	"Mis_FSGDI07_CommanderEvacTrondheim",
	"Mis_FSNOD08_CommandSaveCivilians1",
	"Mis_FSNOD08_CommandSaveCivilians2",
	"Mis_FSNOD08_CommandReinforcements",
	"Mis_FSGDI05_CultistAMutantAbomination",
	"Mis_FSGDI05_CultistAKillMutant",
	"Mis_FSGDI05_CultistAStopThief",
	"Mis_FSGDI05_CultistAKillHeretics",
	"Mis_FSGDI05_CultistADoNotLetEscape",
	"Mis_FSGDI05_CultistALeaderKilled",
	"Mis_FSGDI05_CultistAHereafter",
	"Mis_FSGDI06_CyborgTerminateLifeforms",
	"Mis_FSGDI06_CyborgWillOfCABAL",
	"Mis_FSGDI08_CyborgError",
	"Mis_FSGDI08_CyborgSystemFailure",
	"Mis_FSGDI08_CyborgMalfunction",
	"Mis_FSGDI08_CyborgGetIn",
	"Mis_FSGDI08_CyborgIntruderAlert",
	"Mis_FSGDI08_CyborgNotOneOfUs",
	"Mis_FSGDI08_CyborgFireInTheHole",
	"Mis_FSGDI08_CyborgProceedingToTarget",
	"Mis_FSGDI08_CyborgSequenceEngaged",
	"Mis_FSGDI06_SoldierOpenFire",
	"Mis_FSGDI03_SoldierACivsShootingAtUs",
	"Mis_FSGDI03_SoldierBSoAreShiners",
	"Mis_FSNOD07_NodCommandStationCaptured",
	"Mis_FSGDI06_GDICABALHasBetrayedUs",
	"Mis_FSNOD01_GDISoldierWhatWasThat",
	"Mis_FSNOD01_GDISoldierLetsCheck",
	"Mis_FSNOD01_GDISoldierDidYouHear",
	"Mis_FSNOD01_GDISoldierSheAintGoing",
	"Mis_FSNOD01_GDISoldierHeadBack",
	"Mis_FSNOD01_GDISoldierShootIt",
	"Mis_FSNOD02_GDISoldierGetCivsOutNow",
	"Mis_FSNOD02_GDISoldierUnderAttack",
	"Mis_FSNOD02_GDISoldierWhatTheHell",
	"Mis_FSNOD02_GDISoldierWhereAre",
	"Mis_FSGDI09_GDINodIsUploading",
	"Mis_FSGDI09_GDICodeReceived",
	"Mis_FSGDI09_GDIFirestormOffline",
	"Mis_FSGDI09_GDICodeFragmentRetreived",
	"Mis_FSGDI04_GDILaserPostsStronger",
	"EVA_DropPodsAvailable",
	"Mis_FSGDI05_CultistBWelcomeTraveler",
	"Mis_FSGDI05_JebJoinUs",
	"Mis_FSGDI05_JebJoinMe",
	"Mis_FSGDI05_CultistBExistenceIsFutile",
	"Mis_FSGDI05_CultistBComingToJoinYou",
	"Mis_FSGDI05_JebMessenger",
	"Mis_FSGDI05_JebComeToMe",
};

static_assert(std::size(BuiltinSpeechNames) == VOX_COUNT, "one name per built-in speech");
static_assert(std::size(Speech) == VOX_COUNT, "one file per built-in speech");

int const MAX_SPEECH_ENTRIES = 65536;

std::vector<SpeechEntryClass> RegistryEntries;
bool RegistryUsesCustomList = false;
bool RegistryInitialized = false;


std::string Lower(std::string_view text)
{
	std::string result(text);
	std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return((char)std::tolower(c)); });
	return(result);
}


bool Equals_No_Case(std::string const & left, char const * right)
{
	return(_stricmp(left.c_str(), right) == 0);
}


bool Is_Space(char c)
{
	return((unsigned char)c <= 32);
}


std::string Trim(std::string_view text)
{
	std::size_t start = 0;
	while (start < text.size() && Is_Space(text[start])) {
		start++;
	}
	std::size_t end = text.size();
	while (end > start && Is_Space(text[end - 1])) {
		end--;
	}
	return(std::string(text.substr(start, end - start)));
}


bool Looks_Numeric(std::string_view text)
{
	if (text.empty()) {
		return(false);
	}
	std::size_t index = (text[0] == '-' || text[0] == '+') ? 1 : 0;
	if (index >= text.size()) {
		return(false);
	}
	return(std::all_of(text.begin() + index, text.end(), [](unsigned char c) { return(std::isdigit(c) != 0); }));
}


bool Is_Valid_Name(std::string_view name)
{
	if (name.empty() || name.size() > SPEECH_NAME_MAX) {
		return(false);
	}
	if (_stricmp(std::string(name).c_str(), "none") == 0 || _stricmp(std::string(name).c_str(), "<none>") == 0) {
		return(false);
	}
	if (Looks_Numeric(name)) {
		return(false);
	}
	for (char c : name) {
		if (Is_Space(c) || c == ',') {
			return(false);
		}
	}
	return(true);
}


bool Is_Valid_Sound(std::string_view sound)
{
	if (sound.empty() || sound.size() > SPEECH_NAME_MAX) {
		return(false);
	}
	for (char c : sound) {
		if (Is_Space(c) || c == ',' || c == '.' || c == '/' || c == '\\' || c == ':') {
			return(false);
		}
	}
	return(true);
}


// Keys defined by the EVA.INI format or reserved for later speech settings. Any other key in
// an entry section is a side-specific sound override.
bool Is_Reserved_Key(std::string const & key)
{
	static char const * const Reserved[] = {
		"Sound", "Text", "Category", "Priority", "Control", "Delay", "Volume", "FShift",
		"Limit", "MinVolume", "VShift", "Type", "Subtitle", "Caption"
	};
	for (char const * name : Reserved) {
		if (Equals_No_Case(key, name)) {
			return(true);
		}
	}
	return(false);
}


bool Is_Integer(std::string const & text, long & value)
{
	if (text.empty()) {
		return(false);
	}
	char * end = NULL;
	value = std::strtol(text.c_str(), &end, 10);
	return(end != text.c_str() && end != NULL && *end == '\0');
}


bool Is_Entry_Valid(SpeechEntryClass const & entry)
{
	if (!Is_Valid_Name(entry.Name) || !Is_Valid_Sound(entry.Sound)) {
		return(false);
	}
	std::set<std::string> sides;
	for (std::pair<std::string, std::string> const & side : entry.SideSounds) {
		if (!Is_Valid_Name(side.first) || !Is_Valid_Sound(side.second)) {
			return(false);
		}
		if (!sides.insert(Lower(side.first)).second) {
			return(false);
		}
	}
	return(true);
}


bool Is_List_Valid(std::vector<SpeechEntryClass> const & entries)
{
	if (entries.empty() || entries.size() > (std::size_t)MAX_SPEECH_ENTRIES) {
		return(false);
	}
	std::set<std::string> seen;
	for (SpeechEntryClass const & entry : entries) {
		if (!Is_Entry_Valid(entry)) {
			return(false);
		}
		if (!seen.insert(Lower(entry.Name)).second) {
			return(false);
		}
	}
	return(true);
}


void DebugLog_Name_Failure(char const * what, char const * value)
{
	DebugString("EVA.INI: %s '%s'; the speech list is refused.\n", what, value != NULL ? value : "");
}


void Ensure_Registry(void)
{
	if (!RegistryInitialized) {
		Speech_Registry_Reset();
	}
}

} // namespace


/// <summary>
/// Fetches the stable built-in announcement name for a speech number.
/// </summary>
/// <returns>The name, or nullptr when the number is not a built-in speech.</returns>
char const * Speech_Builtin_Name(VoxType speech)
{
	if (speech < VOX_FIRST || speech >= VOX_COUNT) {
		return(nullptr);
	}
	return(BuiltinSpeechNames[(int)speech]);
}


/// <summary>
/// Fetches the historical audio file name for a built-in speech number.
/// </summary>
/// <returns>The base file name, or nullptr when the number is not a built-in speech.</returns>
char const * Speech_Builtin_File(VoxType speech)
{
	if (speech < VOX_FIRST || speech >= VOX_COUNT) {
		return(nullptr);
	}
	return(Speech[(int)speech]);
}


/// <summary>
/// Resolves a stable built-in announcement name or a historical speech file name.
/// </summary>
/// <returns>The built-in speech number, or VOX_NONE when the name matches none.</returns>
VoxType Speech_From_Builtin_Name(char const * name)
{
	if (name == NULL || name[0] == '\0' || _stricmp(name, "none") == 0 || _stricmp(name, "<none>") == 0) {
		return(VOX_NONE);
	}
	for (int index = 0; index < VOX_COUNT; index++) {
		if (_stricmp(name, BuiltinSpeechNames[index]) == 0 || _stricmp(name, Speech[index]) == 0) {
			return((VoxType)index);
		}
	}
	return(VOX_NONE);
}


/// <summary>
/// Replaces the active announcement registry with the built-in announcements.
/// </summary>
void Speech_Registry_Reset(void)
{
	RegistryEntries.clear();
	RegistryEntries.reserve(VOX_COUNT);
	for (int index = 0; index < VOX_COUNT; index++) {
		SpeechEntryClass entry;
		entry.Name = BuiltinSpeechNames[index];
		entry.Sound = Speech[index];
		RegistryEntries.push_back(std::move(entry));
	}
	RegistryUsesCustomList = false;
	RegistryInitialized = true;
}


/// <summary>
/// Reads a custom announcement list from EVA.INI.
/// A valid list replaces every built-in announcement. A malformed list, a missing
/// [DialogList] section, a duplicate name or a name whose entry section is missing is
/// refused, and the active registry stays unchanged.
/// </summary>
/// <returns>bool; Was the custom list accepted?</returns>
bool Speech_Registry_Read(INIClass const & ini)
{
	Ensure_Registry();

	static char const * const DIALOG_LIST = "DialogList";
	if (!ini.Section_Present(DIALOG_LIST)) {
		DebugString("EVA.INI: [%s] is missing; the built-in announcements are used.\n", DIALOG_LIST);
		return(false);
	}

	int const count = ini.Entry_Count(DIALOG_LIST);
	if (count <= 0) {
		DebugString("EVA.INI: [%s] is empty; the built-in announcements are used.\n", DIALOG_LIST);
		return(false);
	}

	std::vector<SpeechEntryClass> entries;
	entries.reserve((std::size_t)count);
	std::set<std::string> seen;

	for (int index = 0; index < count; index++) {
		char const * key = ini.Get_Entry(DIALOG_LIST, index);
		std::string name = Trim(ini.Get_String(DIALOG_LIST, key != NULL ? key : "", ""));
		if (!Is_Valid_Name(name)) {
			DebugLog_Name_Failure("invalid announcement name", name.c_str());
			return(false);
		}
		if (!seen.insert(Lower(name)).second) {
			DebugLog_Name_Failure("duplicate announcement name", name.c_str());
			return(false);
		}
		if (!ini.Section_Present(name.c_str())) {
			DebugLog_Name_Failure("missing announcement section", name.c_str());
			return(false);
		}

		SpeechEntryClass entry;
		entry.Name = name;
		std::string sound = Trim(ini.Get_String(name.c_str(), "Sound", ""));
		if (sound.empty()) {
			sound = name;
		}
		if (!Is_Valid_Sound(sound)) {
			DebugLog_Name_Failure("invalid sound name", sound.c_str());
			return(false);
		}
		entry.Sound = sound;

		int const section_entries = ini.Entry_Count(name.c_str());
		for (int side_index = 0; side_index < section_entries; side_index++) {
			char const * side_key = ini.Get_Entry(name.c_str(), side_index);
			if (side_key == NULL) {
				continue;
			}
			std::string key_name(side_key);
			if (Is_Reserved_Key(key_name)) {
				continue;
			}
			std::string side_sound = Trim(ini.Get_String(name.c_str(), side_key, ""));
			if (side_sound.empty()) {
				continue;
			}
			if (!Is_Valid_Name(key_name) || !Is_Valid_Sound(side_sound)) {
				DebugLog_Name_Failure("invalid side mapping", key_name.c_str());
				return(false);
			}
			entry.SideSounds.emplace_back(key_name, side_sound);
		}

		if (!Is_Entry_Valid(entry)) {
			return(false);
		}
		entries.push_back(std::move(entry));
	}

	if (!Is_List_Valid(entries)) {
		return(false);
	}
	RegistryEntries = std::move(entries);
	RegistryUsesCustomList = true;
	RegistryInitialized = true;
	return(true);
}


/// <summary>
/// Replaces the active announcement registry with a saved list.
/// The list is validated with the same rules as EVA.INI, and is refused as a whole when any
/// name is empty, duplicated or malformed.
/// </summary>
/// <returns>bool; Was the saved list accepted?</returns>
bool Speech_Registry_Restore(std::vector<SpeechEntryClass> const & entries, bool is_custom)
{
	if (!Is_List_Valid(entries)) {
		return(false);
	}
	RegistryEntries = entries;
	RegistryUsesCustomList = is_custom;
	RegistryInitialized = true;
	return(true);
}


bool Speech_Registry_Is_Custom(void)
{
	Ensure_Registry();
	return(RegistryUsesCustomList);
}


int Speech_Entry_Count(void)
{
	Ensure_Registry();
	return((int)RegistryEntries.size());
}


SpeechEntryClass const * Speech_Get_Entry(int index)
{
	Ensure_Registry();
	if (index < 0 || index >= (int)RegistryEntries.size()) {
		return(nullptr);
	}
	return(&RegistryEntries[(std::size_t)index]);
}


/// <summary>
/// Finds an announcement by its stable name, ignoring case.
/// </summary>
/// <returns>The entry, or nullptr when the active registry has no such name.</returns>
SpeechEntryClass const * Speech_Find_Entry(char const * name)
{
	if (name == NULL || name[0] == '\0') {
		return(nullptr);
	}
	Ensure_Registry();
	for (SpeechEntryClass const & entry : RegistryEntries) {
		if(_stricmp(entry.Name.c_str(), name) == 0) {
			return(&entry);
		}
	}
	return(nullptr);
}


/// <summary>
/// Resolves a stored speech reference to the stable name of the announcement it means.
/// A legacy numeric id becomes the historical built-in name, a built-in audio file name
/// becomes its built-in name, and an active registry name is returned as registered.
/// "none", an empty value and an out-of-range number mean no announcement.
/// An unknown name is returned trimmed so that playback can report it as missing.
/// </summary>
/// <returns>The canonical announcement name, or an empty string for none.</returns>
std::string Speech_Resolve_Reference(char const * text)
{
	if (text == NULL) {
		return(std::string());
	}
	std::string value = Trim(text);
	if (value.empty() || _stricmp(value.c_str(), "none") == 0 || _stricmp(value.c_str(), "<none>") == 0) {
		return(std::string());
	}

	long number = 0;
	if (Is_Integer(value, number)) {
		if (number >= VOX_FIRST && number < VOX_COUNT) {
			return(std::string(BuiltinSpeechNames[(int)number]));
		}
		return(std::string());
	}

	if (SpeechEntryClass const * entry = Speech_Find_Entry(value.c_str())) {
		return(entry->Name);
	}

	VoxType builtin = Speech_From_Builtin_Name(value.c_str());
	if (builtin != VOX_NONE) {
		return(std::string(BuiltinSpeechNames[(int)builtin]));
	}

	return(value);
}


/// <summary>
/// Fetches the audio file base name an announcement uses for a side.
/// The side override replaces Sound= for that side; without one, or when the side has no
/// override, Sound= is used.
/// </summary>
/// <returns>The base file name, without its extension.</returns>
char const * Speech_Entry_Sound(SpeechEntryClass const & entry, char const * side_name)
{
	if (side_name != NULL && side_name[0] != '\0') {
		for (std::pair<std::string, std::string> const & side : entry.SideSounds) {
			if (_stricmp(side.first.c_str(), side_name) == 0) {
				return(side.second.c_str());
			}
		}
	}
	return(entry.Sound.c_str());
}


/// <summary>
/// Determines whether an announcement is an EVA line, which Disable Speech suppresses.
/// The rule follows the announcement's stable name or its default Sound=, never its
/// subtitle category.
/// </summary>
bool Speech_Is_Eva_Entry(SpeechEntryClass const & entry)
{
	if (_strnicmp(entry.Name.c_str(), "EVA_", 4) == 0) {
		return(true);
	}
	return(_strnicmp(entry.Sound.c_str(), "00-", 3) == 0 || _strnicmp(entry.Sound.c_str(), "01-", 3) == 0);
}
