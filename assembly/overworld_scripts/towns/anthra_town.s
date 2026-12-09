.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"
.include "../asm_defines.s"

.equ Mom, 0x1
.equ Rival, 0x2
.equ RivalInAnthraOverworld, 0x8
.equ StoryEventVar, 0x4055
.equ PlayerCalledDownstairs, 0x1
.equ PlayerMetWithRivalAtHouse, 0x2
.equ PlayerMetWithRival, 0x3
.equ PlayerAllowedToGoOnJourney, 0x4
.equ PlayerAndRivalCanGoOnJourney, 0x5

.global MapScript_AnthraTown
MapScript_AnthraTown:
	mapscript MAP_SCRIPT_ON_LOAD MapLoadScript_HidePostCreditsNPCs
	mapscript MAP_SCRIPT_ON_TRANSITION MapEntryScript_AnthraTown_FlightSpot
	mapscript MAP_SCRIPT_ON_FRAME_TABLE LevelScripts_AnthraTown_MeetingWithRival
	.byte MAP_SCRIPT_TERMIN

MapLoadScript_HidePostCreditsNPCs:
	compare 0x4070 0x1 @ Post-credits sequence is active
	if equal _goto End @ In post-credits; partygoers are shown
	setflag 0x19 @ Temp flag used to hide partygoers
	end

MapEntryScript_AnthraTown_FlightSpot:
    setworldmapflag 0x890
	setvar 0x406F 0x0 @ Disable credits, in case the player exited the game after entering the Hall of Fame
    end

LevelScripts_AnthraTown_MeetingWithRival:
	levelscript StoryEventVar PlayerAllowedToGoOnJourney LevelScript_DepartingWithRival
	levelscript 0x4070 0x1 LevelScript_PostCreditsParty
	levelscript 0x4070 0x2 LevelScript_PostCreditsEclipse
	.hword LEVEL_SCRIPT_TERMIN

LevelScript_DepartingWithRival:
	pause DELAY_HALFSECOND
	playbgm 0x195
	applymovement RivalInAnthraOverworld m_RivalMeetPlayerAtJourneyStart
	waitmovement ALLEVENTS
	msgbox gText_AnthraTown_RivalCanGoOnJourney MSG_NORMAL
	sound 0x15 @ Exclaim
	applymovement RivalInAnthraOverworld m_Surprise
	msgbox gText_AnthraTown_ReturnToSeleneAndHawthorne MSG_NORMAL
	applymovement RivalInAnthraOverworld m_RivalReturnsToRoute17
	waitmovement ALLEVENTS
	hidesprite RivalInAnthraOverworld
	setflag 0x02F @ Hide rival in Anthra overworld
	clearflag 0x02D @ Show rival on route 17
	setvar StoryEventVar PlayerAndRivalCanGoOnJourney
	fadedefaultbgm
	end

MapEntryScript_PlayersHouse_HealingSpot:
    sethealingplace 0x01 @ Player's House
	call ResetRoute11PlutoEventOnWhiteout
	call ResetUteyaVillageGymFlagsOnWhiteout
    end

.global EventScript_AnthraTown_PlayersPoster
EventScript_AnthraTown_PlayersPoster:
	lock
	msgbox gText_AnthraTown_PlayersPoster MSG_NORMAL
	end

.global EventScript_AnthraTown_NESClassic
EventScript_AnthraTown_NESClassic:
	lock
	msgbox gText_AnthraTown_NESClassic MSG_NORMAL
	end

.global EventScript_AnthraTown_BattleFrontierSandbox
EventScript_AnthraTown_BattleFrontierSandbox:
	lock
	checkflag 0x828 @ Pokemon menu enabled, indicates player has taken a starter pokemon
	if SET _goto End @ Sandbox no longer available
	msgbox gText_AnthraTown_BattleFrontierSandbox MSG_YESNO
	compare LASTRESULT NO
	if equal _goto AnthraTown_ChoseNotToGoToBattleFrontierSandbox
	setflag 0x29D @ In the frontier sandbox; used to prevent leaving the sandbox
	setvar LASTRESULT 4
	callasm DebugMenu_ProcessGiveItem @ Give TMs and HMs
	setvar LASTRESULT 6
	callasm DebugMenu_ProcessGiveItem @ Give Mega stones and typed Z-Crystals
	additem ITEM_MEGA_RING 1
	givepokemon SPECIES_JIRACHI 50 ITEM_STAR_PIECE
	additem ITEM_POKE_CHIP 100
	addmoney 50000
	setflag 0x82F @ Enable running shoes
	setflag 0x914 @ Enable auto run
	setflag 0x828 @ Enable Pokemon Menu
	callasm FrontierChallenge_InitDataIfNeeded
	setvar 0x4074 1 @ Cancel frontier cutscene
	callasm FillBoxesWithFrontierSpreads
	warp 3 15 0 @ Pokemon Center
	release
	end

AnthraTown_ChoseNotToGoToBattleFrontierSandbox:
	msgbox gText_LaplazTownNPCHouses_Monty_No MSG_NORMAL @ Reusing this
	end

.global EventScript_AnthraTown_FlowerGirl
EventScript_AnthraTown_FlowerGirl:
    npcchatwithmovement gText_AnthraTown_FlowerGirl m_LookLeft
    end

.global EventScript_AnthraTown_TechnologyMan
EventScript_AnthraTown_TechnologyMan:
	npcchat gText_AnthraTown_TechnologyMan
	end

.global EventScript_AnthraTown_OldMan
EventScript_AnthraTown_OldMan:
	checkflag 0x258 @ First rival battle completed
	if SET _goto OldManAfterStarter
	npcchatwithmovement gText_AnthraTown_OldMan_BeforeStarter m_LookRight
	end

OldManAfterStarter:
    npcchatwithmovement gText_AnthraTown_OldMan m_LookRight
    end

.global EventScript_AnthraTown_Gabby
EventScript_AnthraTown_Gabby:
	npcchatwithmovement gText_AnthraTown_Gabby m_LookUp
	end

.global EventScript_AnthraTown_Ty
EventScript_AnthraTown_Ty:
	npcchatwithmovement gText_AnthraTown_Ty m_LookLeft
	end

.global EventScript_AnthraTown_FootprintGuy
EventScript_AnthraTown_FootprintGuy:
	compare StoryEventVar 0x7 @ Player can go on journey
	if equal _goto End
	getplayerpos 0x4001 0x4002
	compare 0x4001 0x1
	if equal _call PlayerAlarmed
	npcchatwithmovement gText_AnthraTown_FootprintGuy m_LookUp
	compare 0x4001 0x1
	if equal _call PlayerWalkBack
	end

PlayerAlarmed:
	sound 0x15 @ Exclaim
	applymovement PLAYER m_LookDown
	waitmovement PLAYER
	applymovement PLAYER m_Surprise
	waitmovement PLAYER
	return

PlayerWalkBack:
	applymovement PLAYER m_WalkRight
	return

.global EventScript_AnthraTown_RivalMom
EventScript_AnthraTown_RivalMom:
	lock
	compare StoryEventVar PlayerMetWithRivalAtHouse
	if lessorequal _goto EventScript_AnthraTown_RivalMomBeforeProfessor
	compare StoryEventVar PlayerMetWithRival
	if lessorequal _goto EventScript_AnthraTown_RivalMomPersuaded
	faceplayer
	npcchatwithmovement gText_AnthraTown_RivalMomAfterJourneyStarts m_LookRight
	release
	end

EventScript_AnthraTown_RivalMomBeforeProfessor:
	faceplayer
	npcchatwithmovement gText_AnthraTown_RivalMom m_LookRight
	release
	end

EventScript_AnthraTown_RivalMomPersuaded:
	msgbox gText_AnthraTown_RivalMomBeingPersuaded MSG_NORMAL
	release
	end

.global EventScript_AnthraTown_RivalInTheirHome
EventScript_AnthraTown_RivalInTheirHome:
	msgbox gText_AnthraTown_RivalPersuadingMom MSG_NORMAL
	release
	end

.global EventScript_AnthraTown_MomMain
EventScript_AnthraTown_MomMain:
	lock
	faceplayer
	checkflag 0x258 @ First rival battle completed
	if SET _goto EventScript_AnthraTown_MomRestPrompt
	compare StoryEventVar PlayerMetWithRival
	if equal _goto EventScript_AnthraTown_PersuadingMomToGoOnJourney
	compare StoryEventVar PlayerAllowedToGoOnJourney
	if equal _goto MomWishesSafeJourney
	msgbox gText_AnthraTown_MomLeaveHome MSG_KEEPOPEN
	closeonkeypress
	applymovement Mom m_LookLeft
	waitmovement 0x0
	goto End

MomWishesSafeJourney:
	npcchatwithmovement gText_AnthraTown_MomLeaveHomeAfterRunningShoes m_LookLeft
	goto End

EventScript_AnthraTown_MomRestPrompt:
	msgbox gText_AnthraTown_MomRestPrompt MSG_KEEPOPEN
	closeonkeypress
	call PlayerHeal
	incrementgamestat 16
	setvar 0x40AE 0x3 @ Fully charge the Poke Vial
	msgbox gText_AnthraTown_MomPokemonAreHealthy MSG_KEEPOPEN
	release
	end

EventScript_AnthraTown_PersuadingMomToGoOnJourney:
	checkflag 0x93D @ Skipping Cutscenes
	if SET _goto SkippingCutscene_AnthraTown_AskingMomToGoOnJourney
	msgbox gText_AnthraTown_ConvincingPlayerMom MSG_YESNO
	compare LASTRESULT YES
	if notequal _goto EventScript_AnthraTown_MomPlayerSaidNoToAccompanyingRival
	msgbox gText_AnthraTown_MomGivesRunningShoes MSG_NORMAL
	call EnableRunningShoes
	normalmsg
	msgbox gText_AnthraTown_MomGivesTownMap MSG_NORMAL
	obtainitem ITEM_TOWN_MAP 0x1
	msgbox gText_AnthraTown_MomSendsPlayerOff MSG_NORMAL
	setvar StoryEventVar PlayerAllowedToGoOnJourney
	setflag 0x002E @ Hide rival in their home
	clearflag 0x02F @ Show rival in Anthra Overworld
	end

EventScript_AnthraTown_MomPlayerSaidNoToAccompanyingRival:
	msgbox gText_AnthraTown_ConvincingPlayerMom_PlayerDeclined MSG_NORMAL
	applymovement Mom m_LookLeft
	end

.global MapScript_AnthraTown_GameStartup
MapScript_AnthraTown_GameStartup:
	mapscript MAP_SCRIPT_ON_FRAME_TABLE LevelScripts_AnthraTown_GenChoice
	.byte MAP_SCRIPT_TERMIN

LevelScripts_AnthraTown_GenChoice:
	levelscript 0x4056 0 GameCustomizationMain
	.hword LEVEL_SCRIPT_TERMIN

TileScript_AnthraTown_RivalArrival:
	compare StoryEventVar PlayerCalledDownstairs
	IF greaterorequal _goto End
	checkflag 0x93D @ Skipping Cutscenes
	if SET _goto SkippingCutscene_GameStart_InPlayersRoom
	sound 0x15 @ Exclaim
	applymovement PLAYER m_Surprise
	msgbox gText_AnthraTown_RivalArrival MSG_NORMAL
	setvar StoryEventVar PlayerCalledDownstairs
	clearflag 0x02B @ Show the professor, champion, and tv crew from this point forward (hidden by default by game setup)
	clearflag 0x02C @ Show the rival from this point forward (hidden by default by game startup)
	goto End

.global MapScript_AnthraTown_MeetingRival
MapScript_AnthraTown_MeetingRival:
	mapscript MAP_SCRIPT_ON_TRANSITION MapEntryScript_PlayersHouse_HealingSpot
	mapscript MAP_SCRIPT_ON_FRAME_TABLE LevelScripts_AnthraTown_MeetingRival
	.byte MAP_SCRIPT_TERMIN

LevelScripts_AnthraTown_MeetingRival:
	levelscript StoryEventVar PlayerCalledDownstairs LevelScript_AnthraTown_MeetingRival
	.hword LEVEL_SCRIPT_TERMIN

LevelScript_AnthraTown_MeetingRival:
	checkflag 0x93D @ Skipping Cutscenes
	if SET _goto SkippingCutscene_GameStart_MeetingRivalDownstairs
	compare StoryEventVar PlayerMetWithRivalAtHouse
	if equal _goto End
	sound 0x15 @ Exclaim
	applymovement Rival m_Surprise
	pause DELAY_HALFSECOND
	playbgm 0x195
	applymovement Rival m_RivalWalkUp
	waitmovement ALLEVENTS
	msgbox gText_AnthraTown_MeetingRival MSG_YESNO
	switch LASTRESULT
	case YES, RememberingToday _call
	case NO, NotRememberingToday _call
	msgbox gText_AnthraTown_RivalExplainingChampionSeleneComing MSG_NORMAL
	checkflag 0x945 @ Divergent mode
	if NOT_SET _call RivalRaceStandard
	if SET _call RivalRaceDivergent
	applymovement Rival m_RivalRunOut
	waitmovement ALLEVENTS
	msgbox gText_AnthraTown_RivalPause MSG_NORMAL
	sound 0x15 @ Exclaim
	applymovement Rival m_Surprise
	waitmovement ALLEVENTS
	pause DELAY_HALFSECOND
	applymovement Rival m_RivalReturn
	waitmovement ALLEVENTS
	pause DELAY_HALFSECOND
	msgbox gText_AnthraTown_RivalThanksMom MSG_NORMAL
	applymovement Rival m_LookUp
	msgbox gText_AnthraTown_RivalUrgesPlayer MSG_NORMAL
	applymovement Rival m_RivalRunOutAgain
	waitmovement ALLEVENTS
	sound 0x8 @ Door opening
	pause DELAY_HALFSECOND
	hidesprite Rival
	fadedefaultbgm
	pause DELAY_HALFSECOND
	applymovement Mom m_LookUp
	applymovement PLAYER m_LookDown
	pause DELAY_HALFSECOND
	msgbox gText_AnthraTown_MomEncouragesPlayer MSG_NORMAL
	applymovement Mom m_LookLeft
	setvar StoryEventVar PlayerMetWithRivalAtHouse
	setflag 0x02C @ Hide the rival from this point forward
	call SetGameInitializationFlags
	end

RememberingToday:
	msgbox gText_AnthraTown_RivalRememberingToday MSG_NORMAL
	return

NotRememberingToday:
	msgbox gText_AnthraTown_RivalNotRememberingToday MSG_NORMAL
	return

RivalRaceStandard:
	msgbox gText_AnthraTown_RivalExplainingChampionSeleneComing_RaceStandard MSG_NORMAL
	return

RivalRaceDivergent:
	msgbox gText_AnthraTown_RivalExplainingChampionSeleneComing_RaceDivergent MSG_NORMAL
	return

.global SignScript_AnthraTown_PlayersHouse
SignScript_AnthraTown_PlayersHouse:
	lock
	msgbox gText_AnthraTown_PlayersHouseMailbox MSG_SIGN
	addvar 0x400B 0x1
	compare 0x400B 5
	if equal _goto GiveRareCandies
	end

@ This is for people who want to nuzlocke
GiveRareCandies:
	callasm GiveUpTo999RareCandies
	end

.global SignScript_AnthraTown_RivalsHouse
SignScript_AnthraTown_RivalsHouse:
	lock
	msgbox gText_AnthraTown_RivalsHouseMailbox MSG_SIGN
	addvar 0x400C 0x1
	compare 0x400C 5
	if equal _goto GivePokeChips
	end

@ This is also for nuzlockers
GivePokeChips:
	callasm GiveUpTo999PokeChips
	end

.global SignScript_AnthraTown_TownPlacard
SignScript_AnthraTown_TownPlacard:
	lock
	msgbox gText_AnthraTown_TownPlacardSign MSG_SIGN
	end

.global SignScript_AnthraTown_RivalsBooks
SignScript_AnthraTown_RivalsBooks:
	lock
	msgbox gText_AnthraTown_RivalsBooks MSG_SIGN
	end

.global SignScript_AnthraTown_RivalsFamilyPictures
SignScript_AnthraTown_RivalsFamilyPictures:
	lock
	msgbox gText_AnthraTown_RivalsFamilyPicture MSG_SIGN
	end

.global EventScript_AnthraTown_ChampionFanatic
EventScript_AnthraTown_ChampionFanatic:
	lock
	faceplayer
	msgbox gText_AnthraTown_ChampionFanatic_Intro MSG_YESNO
	compare LASTRESULT NO
	if equal _goto DoNotWantToKnowStats
	goto LearnGameStats
	end

DoNotWantToKnowStats:
	msgbox gText_AnthraTown_ChampionFanatic_DoNotWantToKnowStats MSG_NORMAL
	goto DoneHearingStats

DoneHearingStats:
	npcchatwithmovement gText_AnthraTown_ChampionFanatic_AfterStatsChat m_LookDown
	release
	end

LearnGameStats:
	msgbox gText_AnthraTown_ChampionFanatic_WantToKnowStats MSG_NORMAL
	callasm OpenGameStatsMenu
	waitstate
	goto DoneHearingStats

m_RivalWalkUp: .byte walk_up, walk_up, walk_right, walk_right, walk_right, walk_up, look_right, end_m
m_RivalRunOut: .byte run_left, run_down, run_left, run_left, run_left, run_left, run_down, run_down, run_down, run_down, end_m
m_RivalReturn: .byte walk_up, walk_up, look_right, end_m
m_RivalRunOutAgain: .byte run_down, run_down, run_down, end_m
m_RivalMeetPlayerAtJourneyStart: .byte walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, look_up, end_m
m_RivalReturnsToRoute17: .byte walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, end_m

// Post-Credits Party
LevelScript_PostCreditsParty:
	showsprite 0x9 @ Mom
	showsprite 0xA @ Rival
	showsprite 0xB @ Old man
	showsprite 0xC @ Youngster
	showsprite 0xD @ Alistair
	applymovement 0xA m_RivalMeetPlayerAtJourneyStart
	waitmovement 0xA
	msgbox gText_AnthraTown_PostCredits_RivalCollectingPlayer MSG_NORMAL
	applymovement 0xA m_RivalBringsPlayerToParty
	applymovement PLAYER m_PlayerArrivesAtTheParty
	waitmovement PLAYER
	pause DELAY_HALFSECOND
	msgbox gText_AnthraTown_PostCredits_RivalStartingParty MSG_NORMAL
	applymovement 0xA m_LookUp
	pause DELAY_HALFSECOND
	applymovement 0xA m_LookDown
	pause DELAY_HALFSECOND
	msgbox gText_AnthraTown_PostCredits_RivalCallsForEveryoneToGather MSG_NORMAL
	applymovement 0x9 m_Surprise
	applymovement 0xB m_Surprise
	applymovement 0xC m_Surprise
	sound 0x15 @ Exclaim
	pause DELAY_1SECOND
	applymovement 0xA m_LookLeft
	applymovement 0x9 m_MomWalksToPlayer
	applymovement 0xB m_OldManWalksToPlayer
	applymovement 0xC m_YoungsterWalksToPlayer
	waitmovement ALLEVENTS
	applymovement PLAYER m_LookLeft
	playbgm 416 0x1 @ Accumula Town, permanent
	msgbox gText_AnthraTown_PostCredits_MomCongratulatesPlayer MSG_NORMAL
	applymovement PLAYER m_LookUp
	msgbox gText_AnthraTown_PostCredits_OldManCongratulatesPlayer MSG_NORMAL
	applymovement PLAYER m_LookDown
	msgbox gText_AnthraTown_PostCredits_YoungsterCongratulatesPlayer MSG_NORMAL
	applymovement PLAYER m_LookRight
	msgbox gText_AnthraTown_PostCredits_RivalCongratulatesPlayer MSG_NORMAL
	applymovement PLAYER m_Surprise
	applymovement 0xA m_Surprise
	applymovement 0x9 m_Surprise
	applymovement 0xB m_Surprise
	applymovement 0xC m_Surprise
	msgbox gText_AnthraTown_PostCredits_AlistairArrives MSG_NORMAL
	showsprite 0xD
	applymovement PLAYER m_LookDown
	applymovement 0xA m_LookDown
	applymovement 0x9 m_LookDown
	applymovement 0xB m_LookDown
	applymovement 0xC m_YoungsterMovesAside
	applymovement 0xD m_AlistairWalksUp
	waitmovement ALLEVENTS
	msgbox gText_AnthraTown_PostCredits_RivalConfirmsAlistairsArrival MSG_NORMAL
	playbgm 0x114 0x1 @ Unwavering Emotions, carries on into the battle
	msgbox gText_AnthraTown_PostCredits_AlistairAsksToBattle MSG_NORMAL
	applymovement PLAYER m_LookRight
	applymovement 0xA m_LookLeft
	msgbox gText_AnthraTown_PostCredits_RivalAsksIfPlayerWantsToBattle MSG_NORMAL
	applymovement PLAYER m_WalkDown
	applymovement 0xA m_LookDown
	msgbox gText_AnthraTown_PostCredits_RivalCommentsOnPlayerBattlingAlistair MSG_NORMAL
	setvar 0x8000 0xFEFE @ Continue lost battles
	setvar 0x40F0 276 @ Unwavering emotions overrides battle theme 
	msgbox gText_AnthraTown_PostCredits_AlistairPreBattle MSG_NORMAL
	trainerbattle9 0x0 525 0x0 gText_AnthraTown_PostCredits_AlistairWinsOrLoses gText_AnthraTown_PostCredits_AlistairWinsOrLoses
	setvar 0x40F0 0x0
	setvar 0x8000 0x0 @ Do not continue lost battles
	special 0x0 @ Heal the party
	msgbox gText_AnthraTown_PostCredits_AlistairLeaves MSG_NORMAL
	applymovement 0xD m_AlistairWalksAway
	waitmovement 0xD
	applymovement PLAYER m_WalkUp
	waitmovement PLAYER
	applymovement PLAYER m_LookRight
	applymovement 0xA m_LookLeft
	applymovement 0x9 m_LookRight
	applymovement 0xC m_LookLeft
	msgbox gText_AnthraTown_PostCredits_RivalCommentsOnAlistairBattle MSG_NORMAL
	fadescreenspeed FADEOUT_BLACK 0x64 @ Slow fade
	msgboxsign
	msgbox gText_AnthraTown_PostCredits_NextSteps MSG_NORMAL
	msgboxnormal
	hidesprite 0x9
	hidesprite 0xA
	hidesprite 0xB
	hidesprite 0xC
	hidesprite 0xD
	hidesprite 0xE @ Champion Fanatic, hidden because we are moving the player during the fadeout
	applymovement PLAYER m_PlayerReturnsToHouse
	waitmovement PLAYER
	fadescreen FADEIN_BLACK
	addvar 0x4070 0x1
	showsprite 0xE @ Champion Fanatic
	playbgm 0x12C 0x1 @ Default theme, permanent
	setvar 0x4073 0x1 @ Trigger Ultra Episode sequences
	end

LevelScript_PostCreditsEclipse:
	pause DELAY_HALFSECOND
	call StartEclipse
	pause DELAY_1SECOND
	call StopEclipse
	pause DELAY_HALFSECOND
	msgbox gText_AnthraTown_PostCredits_PromptToSeeProfessorSakura MSG_NORMAL
	addvar 0x4070 0x1
	end

m_RivalBringsPlayerToParty: .byte walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, look_left, end_m
m_PlayerArrivesAtTheParty: .byte walk_down, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, walk_right, look_right, end_m
m_MomWalksToPlayer: .byte walk_left, walk_up, walk_left, walk_up, look_right, end_m
m_OldManWalksToPlayer: .byte walk_left, walk_down, walk_down, look_down, end_m
m_YoungsterWalksToPlayer: .byte walk_left, walk_left, walk_left, walk_up, end_m
m_YoungsterMovesAside: .byte walk_right, look_down, end_m
m_AlistairWalksUp: .byte walk_up, walk_up, walk_up, walk_up, end_m
m_AlistairWalksAway: .byte walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_PlayerReturnsToHouse: .byte run_left, run_left, run_left, run_left, run_left, run_left, run_left, run_up, look_down, end_m
