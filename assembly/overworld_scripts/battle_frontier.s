.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"
.include "../asm_defines.s"

.global MapScript_BattleFrontier
MapScript_BattleFrontier:
    mapscript MAP_SCRIPT_ON_TRANSITION MapEntryScript_BattleFrontier_FlightSpot
    mapscript MAP_SCRIPT_ON_FRAME_TABLE LevelScripts_BattleFrontier
    .byte MAP_SCRIPT_TERMIN

MapEntryScript_BattleFrontier_FlightSpot:
    setworldmapflag 0x8B3 @ Visited the Battle Frontier
    end

.global EventScript_BattleFrontier_PokemonCenterResearcher
EventScript_BattleFrontier_PokemonCenterResearcher:
    npcchatwithmovement gText_BattleFrontier_Researcher m_LookDown
    end

LevelScripts_BattleFrontier:
    levelscript 0x4074 0x0 LevelScript_BattleFrontier_InitialCutscene
    .hword LEVEL_SCRIPT_TERMIN

.equ Mort, 23
LevelScript_BattleFrontier_InitialCutscene:
    msgbox gText_BattleFrontier_Cutscene1_CaptainSaysFarewell MSG_NORMAL
    applymovement PLAYER m_BattleFrontier_PlayerWalksToMort
    waitmovement PLAYER
    msgbox gText_BattleFrontier_Cutscene2_MortTalksToBroadcaster MSG_NORMAL
    applymovement 24 m_BattleFrontier_BroadcasterDeparts @ Broadcaster, no need to wait for this
    applymovement Mort m_LookDown
    pause DELAY_HALFSECOND
    applymovement Mort m_Surprise
    playse 0x15 @ Exclaim
    msgbox gText_BattleFrontier_Cutscene3_MortSeesPlayer MSG_NORMAL
    applymovement PLAYER m_WalkUp
    msgbox gText_BattleFrontier_Cutscene3_MortExplainsWhyHeIsThere MSG_NORMAL
    msgbox gText_BattleFrontier_Cutscene4_MortOpensRules MSG_NORMAL
    pause DELAY_HALFSECOND
    applymovement Mort m_Surprise
    playse 0x15 @ Exclaim
    msgbox gText_BattleFrontier_Cutscene5_MortFindsTheSummary MSG_NORMAL
    playbgm 0x110 @ Follow me (instructions)
    msgboxsign
    msgbox gText_BattleFrontier_Cutscene6_MortReadsTheRules MSG_SIGN
    msgboxnormal
    fadedefaultbgm
    msgbox gText_BattleFrontier_Cutscene7_MortAfterInstructions MSG_NORMAL
    msgbox gText_BattleFrontier_Cutscene8_MortDeparts MSG_NORMAL
    applymovement Mort m_BattleFrontier_MortLeaves
    waitmovement Mort
    hidesprite Mort
    hidesprite 24 @ Broadcaster
    callasm FrontierChallenge_InitDataIfNeeded
    setvar 0x4074 1
    end

m_BattleFrontier_PlayerWalksToMort: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, end_m @ 1 space before Mort
m_BattleFrontier_BroadcasterDeparts: .byte walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, walk_left, end_m
m_BattleFrontier_MortLeaves: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, end_m

// NPCs
.equ POKE_CHIP_SALE_WALLET_FULL, 0x0
.equ POKE_CHIP_SALE_CLAMPED, 0x1
.equ POKE_CHIP_SALE_WHOLE_AMOUNT, 0x2

.global EventScript_BattleFrontier_PokemonCenterPokeChipBuyer
EventScript_BattleFrontier_PokemonCenterPokeChipBuyer:
    lock
    faceplayer
    callasm StorePokeChipCount
    buffernumber 0x0 0x8005 @ Take stored PokeChip count
    msgbox gText_BattleFrontier_PokeChipBuyer_Prompt MSG_YESNO
    compare LASTRESULT YES
    if notequal _goto PokeChipBuyer_ChoseNo
    compare 0x8005 0
    if equal _goto PokeChipBuyer_HaveZero
    msgbox gText_BattleFrontier_PokeChipBuyer_YesToSell MSG_NORMAL
    special 0xB3 @ Choose number, stored in LASTRESULT
    waitstate
    compare LASTRESULT 0x0
    if equal _goto PokeChipBuyer_ChoseZero
    comparevars LASTRESULT 0x8005
    if greaterthan _goto PokeChipBuyer_ChoseMoreChipsThanHeld
    copyvar 0x4006 LASTRESULT @ Chips being sold; both sale helpers read this
    callasm StorePokeChipSaleValue @ Trims 0x4006 to what the wallet can hold; BUFFER2 = that count, BUFFER3 = the payout
    compare LASTRESULT POKE_CHIP_SALE_WALLET_FULL
    if equal _goto PokeChipBuyer_WalletFull
    compare LASTRESULT POKE_CHIP_SALE_CLAMPED @ The sale below is for fewer chips than the player asked to sell, so say so first
    if equal _call PokeChipBuyer_WarnWalletNearlyFull
    showmoney 0x0 0x0
    msgbox gText_BattleFrontier_PokeChipBuyer_YesToConfirmChipsChosen MSG_YESNO
    compare LASTRESULT NO
    if equal _goto PokeChipBuyer_ChoseNoDuringPayment
    playse 0xF8 @ Money
    callasm PayForPokeChipSale @ Pays out var 0x4006 chips and removes them from the bag
    updatemoney 0x0 0x0
    waitse
    pause DELAY_HALFSECOND
    hidemoney
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_SaleCompleted m_LookDown
    end

PokeChipBuyer_HaveZero:
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_HaveZeroChips m_LookDown
    release
    end

PokeChipBuyer_ChoseNo:
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_No m_LookDown
    release
    end

PokeChipBuyer_ChoseZero:
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_ChoseZeroChips m_LookDown
    release
    end

PokeChipBuyer_ChoseMoreChipsThanHeld:
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_ChoseMoreChipsThanPlayerHas m_LookDown
    release
    end

@ Not one chip can be paid for, so there is no sale to offer
PokeChipBuyer_WalletFull:
    npcchatwithmovement gText_BattleFrontier_PokeChipBuyer_WalletFull m_LookDown
    release
    end

@ Some of them can. Names the trimmed count before the confirmation quotes it, so the player is never
@ silently asked to agree to a smaller sale than the one they chose.
PokeChipBuyer_WarnWalletNearlyFull:
    msgbox gText_BattleFrontier_PokeChipBuyer_WalletNearlyFull MSG_KEEPOPEN
    return

PokeChipBuyer_ChoseNoDuringPayment:
    hidemoney
    goto PokeChipBuyer_ChoseNo

.global EventScript_BattleFrontier_PokemonCenterCosplayPikachuLady
EventScript_BattleFrontier_PokemonCenterCosplayPikachuLady:
    lock
    faceplayer
    checkflag 0x29B @ Received Cosplay Pikachu
    if SET _goto CosplayLady_OfferCostumeChange
    msgbox gText_BattleFrontier_CosplayLady_Intro MSG_NORMAL
    showpokepic SPECIES_PIKACHU_POP_STAR
    msgbox gText_BattleFrontier_CosplayLady_OffersPikachu MSG_YESNO
    hidepokepic
    compare LASTRESULT NO
    if equal _goto CosplayLady_DeclinedGift
    countpokemon
    compare LASTRESULT 0x6
    if equal _goto CosplayLady_NoPartyRoom
    msgbox gText_BattleFrontier_CosplayLady_GivesPikachu MSG_NORMAL
    setvar 0x8000 MOVE_THUNDERBOLT
    setvar 0x8001 MOVE_NUZZLE
    setvar 0x8002 MOVE_DRAININGKISS
    setvar 0x8003 MOVE_QUICKATTACK
    setvar 0x8004 0x3 @ Ingame gift 3, Cosplay Pikachu
    setvar 0x8005 50 @ Level 50
    setflag 0x29B @ Received Cosplay Pikachu
    fanfare 0x101
    callasm CreateInGameGiftPokemon
    msgbox gText_BattleFrontier_CosplayLady_PikachuObtained MSG_KEEPOPEN
    waitfanfare
    npcchatwithmovement gText_BattleFrontier_CosplayLady_ExplainsCostumes m_LookLeft
    end

CosplayLady_DeclinedGift:
    npcchatwithmovement gText_BattleFrontier_CosplayLady_DeclinedGift m_LookLeft
    end

CosplayLady_NoPartyRoom:
    npcchatwithmovement gText_BattleFrontier_CosplayLady_NoPartyRoom m_LookLeft
    end

CosplayLady_OfferCostumeChange:
    msgbox gText_BattleFrontier_CosplayLady_CostumePrompt MSG_YESNO
    compare LASTRESULT NO
    if equal _goto CosplayLady_DeclinedCostume
    msgbox gText_BattleFrontier_CosplayLady_ChoosePikiPrompt MSG_NORMAL
    special 0x9F @ Select a Pokemon and store its position in 0x8004
    waitstate
    compare 0x8004 0x6 @ Don't continue if the player backed out
    if greaterorequal _goto CosplayLady_DeclinedCostume
    bufferpartypokemon 0x0 0x8004
    callasm StoreIsPartyMonCosplayPikachu
    compare LASTRESULT TRUE
    if notequal _goto CosplayLady_WrongPokemon
    msgbox gText_BattleFrontier_CosplayLady_ChooseCostume MSG_KEEPOPEN
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoiceEveryday 0
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoiceRockStar 1
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoiceBelle 2
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoicePopStar 3
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoicePhD 4
    multichoiceoption gText_BattleFrontier_CosplayLady_ChoiceLibre 5
    multichoiceoption gText_End 6
    multichoice 0x0 0x0 SEVEN_MULTICHOICE_OPTIONS FALSE
    switch LASTRESULT
    case 0, SetCosplayPikachuEveryday
    case 1, SetCosplayPikachuRockStar
    case 2, SetCosplayPikachuBelle
    case 3, SetCosplayPikachuPopStar
    case 4, SetCosplayPikachuPhD
    case 5, SetCosplayPikachuLibre
    goto CosplayLady_CostumeCancelled
    end

CosplayLady_DeclinedCostume:
    npcchatwithmovement gText_BattleFrontier_CosplayLady_DeclinedCostume m_LookLeft
    end

CosplayLady_WrongPokemon:
    npcchatwithmovement gText_BattleFrontier_CosplayLady_WrongPokemon m_LookLeft
    end

CosplayLady_CostumeCancelled:
    npcchatwithmovement gText_BattleFrontier_CosplayLady_DeclinedCostume m_LookLeft
    end

SetCosplayPikachuEveryday:
    checksound
    cry SPECIES_PIKACHU_COSPLAY 0x0
    msgbox gText_BattleFrontier_CosplayLady_CostumeRemoved MSG_NORMAL
    setvar 0x8005 SPECIES_PIKACHU_COSPLAY
    goto FinalizeCosplayPikachuFormChange

SetCosplayPikachuRockStar:
    call ChangeCosplayPikachuFormCommon
    setvar 0x8005 SPECIES_PIKACHU_ROCK_STAR
    goto FinalizeCosplayPikachuFormChange

SetCosplayPikachuBelle:
    call ChangeCosplayPikachuFormCommon
    setvar 0x8005 SPECIES_PIKACHU_BELLE
    goto FinalizeCosplayPikachuFormChange

SetCosplayPikachuPopStar:
    call ChangeCosplayPikachuFormCommon
    setvar 0x8005 SPECIES_PIKACHU_POP_STAR
    goto FinalizeCosplayPikachuFormChange

SetCosplayPikachuPhD:
    call ChangeCosplayPikachuFormCommon
    setvar 0x8005 SPECIES_PIKACHU_PHD
    goto FinalizeCosplayPikachuFormChange

SetCosplayPikachuLibre:
    call ChangeCosplayPikachuFormCommon
    setvar 0x8005 SPECIES_PIKACHU_LIBRE
    goto FinalizeCosplayPikachuFormChange

ChangeCosplayPikachuFormCommon:
    checksound
    cry SPECIES_PIKACHU_COSPLAY 0x0
    fanfare 0x101 @ Get Item / Level Up
    msgbox gText_BattleFrontier_CosplayLady_CostumeChanging MSG_NORMAL
    waitfanfare
    return

FinalizeCosplayPikachuFormChange:
    callasm ChangeCosplayPikachuFormInOverworld
    release
    end

.global EventScript_BattleFrontier_PokemonCenterOldMan
EventScript_BattleFrontier_PokemonCenterOldMan:
    npcchatwithmovement gText_BattleFrontier_PokemonCenterOldMan m_LookUp
    end

.global EventScript_BattleFrontier_PokemonCenterDittoTrader
EventScript_BattleFrontier_PokemonCenterDittoTrader:
    lock
    faceplayer
    checkflag 0x29C @ Did the Junichi trade
    if SET _goto Junichi_TradeComplete
    msgbox gText_BattleFrontier_MasudaDittoTrader_Intro MSG_NORMAL
    setvar 0x8000 5 @ Streak at any facility/format required for trade
    callasm StoreHasAchievedFrontierStreak
    compare LASTRESULT TRUE
    if notequal _goto End
    checkflag 0x945 @ Divergent Mode
    if SET _goto Junichi_SetDivergentTrade
    setvar 0x8008 13 @ Set Trade #13 (Junichi the Ditto)
    goto Junichi_Offer

Junichi_SetDivergentTrade:
    setvar 0x8008 26 @ Set Trade #26 (Junichi the Ditto)
    goto Junichi_Offer

Junichi_Offer:
    copyvar 0x8004 0x8008 @ Set expected mon from Junichi's trade (Rotom-Heat)
    special2 LASTRESULT 0xFC @ Checks the trade set in 0x8004 and buffers the name of the Pokemon wanted and the given Pokemon
    copyvar 0x8009 LASTRESULT
    msgbox gText_BattleFrontier_MasudaDittoTrader_TradeOffer MSG_YESNO
    compare LASTRESULT NO
    if TRUE _goto Junichi_TradeDeclined
    call SelectTradePokemon
    compare 0x8004 0x6
    if greaterorequal _goto Junichi_TradeDeclined
    call CheckTradePokemonSelected
    comparevars LASTRESULT 0x8009
    if notequal _goto Junichi_WrongPokemon
    msgbox gText_BattleFrontier_Junichi_InitiatingTrade MSG_NORMAL
    call InitiateTrade
    setflag 0x29C @ Did the Junichi trade
    goto Junichi_TradeComplete

Junichi_TradeDeclined:
    msgbox gText_BattleFrontier_Junichi_Declined MSG_NORMAL
    goto End

Junichi_WrongPokemon:
    msgbox gText_BattleFrontier_Junichi_WrongPokemon MSG_NORMAL
    goto End

Junichi_TradeComplete:
    msgbox gText_BattleFrontier_Junichi_TradeComplete MSG_NORMAL
    goto End

.global EventScript_BattleFrontier_PokemonCenterWonderPick
EventScript_BattleFrontier_PokemonCenterWonderPick:
    lock
    faceplayer
    callasm StorePokeChipCount
    buffernumber 0x0 0x8005 @ Take stored PokeChip count
    checkflag 0xE41 @ Discount already claimed today
    if SET _goto WonderPick_OfferAtFullPrice
    setvar 0x8006 25
    buffernumber 0x1 0x8006
    msgbox gText_BattleFrontier_WonderPick_PromptFirst MSG_YESNO
    goto WonderPick_AnswerGiven

WonderPick_OfferAtFullPrice:
    setvar 0x8006 50
    buffernumber 0x1 0x8006
    msgbox gText_BattleFrontier_WonderPick_PromptRepeat MSG_YESNO

WonderPick_AnswerGiven:
    compare LASTRESULT NO
    if equal _goto WonderPick_Declined
    checkitem ITEM_POKE_CHIP 0x8006
    compare LASTRESULT TRUE
    if FALSE _goto WonderPick_NotEnoughPokeChips
    countpokemon
    compare LASTRESULT 0x6 @ Checked before paying, so a full party never costs the player chips
    if equal _goto WonderPick_NoPartyRoom
    removeitem ITEM_POKE_CHIP 0x8006
    playse 0xF8 @ Money
    waitse
    msgbox gText_BattleFrontier_WonderPick_Picking MSG_NORMAL
    callasm WonderPickFrontierMon @ BUFFER1 = what was picked, 0x8000 = its species, LASTRESULT = whether it was given
    compare LASTRESULT TRUE
    if notequal _goto WonderPick_Failed
    setflag 0xE41 @ Only set once a pick has been handed over, so a refund doesn't spend the discount
    showpokepic 0x8000
    checksound
    cry 0x8000 0x0
    fanfare 0x101 @ Get Item / Level Up
    msgbox gText_BattleFrontier_WonderPick_Obtained MSG_KEEPOPEN
    waitfanfare
    hidepokepic
    npcchatwithmovement gText_BattleFrontier_WonderPick_Outro m_LookDown
    end

WonderPick_Declined:
    npcchatwithmovement gText_BattleFrontier_WonderPick_Declined m_LookDown
    end

WonderPick_NotEnoughPokeChips:
    npcchatwithmovement gText_BattleFrontier_WonderPick_NotEnoughPokeChips m_LookDown
    end

WonderPick_NoPartyRoom:
    npcchatwithmovement gText_BattleFrontier_WonderPick_NoPartyRoom m_LookDown
    end

@ This should never happen, but refunds chips if the frontier pokemon couldn't be given
WonderPick_Failed:
    additem ITEM_POKE_CHIP 0x8006
    npcchatwithmovement gText_BattleFrontier_WonderPick_Failed m_LookDown
    end

.global EventScript_BattleFrontier_SWTutor1
EventScript_BattleFrontier_SWTutor1:
    call TutorIntro
    call EventScript_Tutors_BattleFrontier1
    compare LASTRESULT TRUE
    if equal _goto TutoringComplete
    end

.global EventScript_BattleFrontier_SWTutor2
EventScript_BattleFrontier_SWTutor2:
    call TutorIntro
    call EventScript_Tutors_BattleFrontier2
    compare LASTRESULT TRUE
    if equal _goto TutoringComplete
    end

.global EventScript_BattleFrontier_SWTutor3
EventScript_BattleFrontier_SWTutor3:
    call TutorIntro
    call EventScript_Tutors_BattleFrontier3
    compare LASTRESULT TRUE
    if equal _goto TutoringComplete
    end

.global EventScript_BattleFrontier_SWTutor4
EventScript_BattleFrontier_SWTutor4:
    call TutorIntro
    call EventScript_Tutors_BattleFrontier4
    compare LASTRESULT TRUE
    if equal _goto TutoringComplete
    end

TutorIntro:
    lock
    faceplayer
    callasm StorePokeChipCount
    buffernumber 0x0 0x8005 @ Take stored PokeChip count
    msgbox gText_BattleFrontier_MoveTutor_Confirmation MSG_YESNO
    compare LASTRESULT YES
    IF FALSE _goto TutoringRejected
    checkitem ITEM_POKE_CHIP 5
    compare LASTRESULT TRUE
    if FALSE _goto NotEnoughPokeChips
    msgbox gText_BattleFrontier_MoveTutor_ConfirmationAccepted MSG_KEEPOPEN
    return

TutoringComplete:
    msgbox gText_BattleFrontier_MoveTutor_Complete MSG_NORMAL
    return

TutoringRejected:
    npcchatwithmovement gText_BattleFrontier_MoveTutor_Rejected m_LookDown
    goto End

NotEnoughPokeChips:
    npcchatwithmovement gText_BattleFrontier_MoveTutor_NotEnoughPokeChips m_LookDown
    goto End

.global EventScript_BattleFrontier_SWBattleItems1
EventScript_BattleFrontier_SWBattleItems1:
    lock
    faceplayer
    msgbox gText_BattleFrontier_BattleItems_Intro MSG_NORMAL
    pokemart BattleItems1
    msgbox gText_BattleFrontier_BattleItems_Outro MSG_NORMAL
    release
    end

.global EventScript_BattleFrontier_SWBattleItems2
EventScript_BattleFrontier_SWBattleItems2:
    lock
    faceplayer
    msgbox gText_BattleFrontier_BattleItems_Intro MSG_NORMAL
    pokemart BattleItems2
    msgbox gText_BattleFrontier_BattleItems_Outro MSG_NORMAL
    release
    end

.global EventScript_BattleFrontier_SWZCrystals
EventScript_BattleFrontier_SWZCrystals:
    lock
    faceplayer
    msgbox gText_BattleFrontier_ZCrystals_Intro MSG_NORMAL
    pokemart ZCrystals
    msgbox gText_BattleFrontier_ZCrystals_Outro MSG_NORMAL
    release
    end

.global EventScript_BattleFrontier_SWSpecialItems
EventScript_BattleFrontier_SWSpecialItems:
    lock
    faceplayer
    msgbox gText_BattleFrontier_SpecialItems_Intro MSG_NORMAL
    pokemart SpecialItems
    msgbox gText_BattleFrontier_SpecialItems_Outro MSG_NORMAL
    release
    end

.align 1
BattleItems1:
    .hword ITEM_LIFE_ORB
    .hword ITEM_FLAME_ORB
    .hword ITEM_TOXIC_ORB
    .hword ITEM_WEAKNESS_POLICY
    .hword ITEM_BLUNDER_POLICY
    .hword ITEM_FOCUS_SASH
    .hword ITEM_LEFTOVERS
    .hword ITEM_BLACK_SLUDGE
    .hword ITEM_HEAVY_DUTY_BOOTS
    .hword ITEM_NONE

.align 1
BattleItems2:
    .hword ITEM_CHOICE_BAND
    .hword ITEM_CHOICE_SPECS
    .hword ITEM_CHOICE_SCARF
    .hword ITEM_PROTECTIVE_PADS
    .hword ITEM_RED_CARD
    .hword ITEM_EJECT_PACK
    .hword ITEM_EVIOLITE
    .hword ITEM_SAFETY_GOGGLES
    .hword ITEM_ROCKY_HELMET
    .hword ITEM_NONE

.align 1
ZCrystals:
    .hword ITEM_PIKANIUM_Z
    .hword ITEM_PIKASHUNIUM_Z
    .hword ITEM_ALORAICHIUM_Z
    .hword ITEM_EEVIUM_Z
    .hword ITEM_DECIDIUM_Z
    .hword ITEM_INCINIUM_Z
    .hword ITEM_PRIMARIUM_Z
    .hword ITEM_KOMMONIUM_Z
    .hword ITEM_MIMIKIUM_Z
    .hword ITEM_SNORLIUM_Z
    .hword ITEM_LYCANIUM_Z
    .hword ITEM_LUNALIUM_Z
    .hword ITEM_SOLGANIUM_Z
    .hword ITEM_NONE

.align 1
SpecialItems:
    .hword ITEM_SHIMMER_STONE
    .hword ITEM_RARE_CANDY
    .hword ITEM_ZEROMIN
    .hword ITEM_HEALTH_WING
    .hword ITEM_MUSCLE_WING
    .hword ITEM_RESIST_WING
    .hword ITEM_GENIUS_WING
    .hword ITEM_CLEVER_WING
    .hword ITEM_SWIFT_WING
    .hword ITEM_WEAK_WING
    .hword ITEM_FRAIL_WING
    .hword ITEM_EXPOSED_WING
    .hword ITEM_DENSE_WING
    .hword ITEM_SIMPLE_WING
    .hword ITEM_SLOW_WING
    .hword ITEM_NONE

.global EventScript_BattleFrontier_SWShadyRelicSeller
EventScript_BattleFrontier_SWShadyRelicSeller:
    lock
    faceplayer
    callasm StorePokeChipCount
	buffernumber 0x0 0x8005 @ Take stored PokeChip count
    msgbox gText_BattleFrontier_RelicSellerIntro MSG_YESNO
    compare LASTRESULT NO
    if equal _goto RelicSellerRejected
    checkitem ITEM_POKE_CHIP 0x2
    compare LASTRESULT TRUE
    if FALSE _goto RelicSellerNotEnoughPokeChips
    removeitem ITEM_POKE_CHIP 0x2
    sound 0xF8 @ Money SE
    waitse
    random 7
    switch LASTRESULT
    case 0, RelicSellerCopper
    case 1, RelicSellerSilver
    case 2, RelicSellerGold
    case 3, RelicSellerVase
    case 4, RelicSellerBand
    case 5, RelicSellerStatue
    case 6, RelicSellerCrown
    goto End

RelicSellerCopper:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_COPPER 1
    goto RelicSellerTradeComplete

RelicSellerSilver:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_SILVER 1
    goto RelicSellerTradeComplete

RelicSellerGold:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_GOLD 1
    goto RelicSellerTradeComplete

RelicSellerVase:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_VASE 1
    goto RelicSellerTradeComplete

RelicSellerBand:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_BAND 1
    goto RelicSellerTradeComplete

RelicSellerStatue:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_STATUE 1
    goto RelicSellerTradeComplete

RelicSellerCrown:
    msgbox gText_BattleFrontier_RelicSellerChoseYes MSG_NORMAL
    obtainitem ITEM_RELIC_CROWN 1
    goto RelicSellerTradeComplete

RelicSellerRejected:
    msgbox gText_BattleFrontier_RelicSellerChoseNo MSG_NORMAL
    goto End

RelicSellerNotEnoughPokeChips:
    msgbox gText_BattleFrontier_RelicSellerNotEnoughChips MSG_NORMAL
    goto End

RelicSellerTradeComplete:
    msgbox gText_BattleFrontier_RelicSellerLeavingForTheDay MSG_NORMAL
    fadescreen FADEOUT_BLACK
    setflag 0xE40 @ Hide relic seller
    hidesprite LASTTALKED
    pause DELAY_1SECOND
    fadescreen FADEIN_BLACK
    goto End

.global EventScript_BattleFrontier_SWMarketGirl
EventScript_BattleFrontier_SWMarketGirl:
    npcchat gText_BattleFrontier_MarketGirl
    end

.global EventScript_BattleFrontier_SWBlackbelt
EventScript_BattleFrontier_SWBlackbelt:
    npcchatwithmovement gText_BattleFrontier_SE_Blackbelt m_LookUp
    end

.global EventScript_BattleFrontier_SWCaptain
EventScript_BattleFrontier_SWCaptain:
    lock
    faceplayer
    checkflag 0x29D @ In battle frontier sandbox
    if SET _goto CaptainInSandbox
    msgbox gText_BattleFrontier_Captain_TsarvosaCityPrompt MSG_YESNO
    compare LASTRESULT NO
    if equal _goto ChoseNotToGoToTheBattleFrontier
    msgbox gText_BattleFrontier_Captain_TsarvosaCityYes MSG_KEEPOPEN
    applymovement LASTTALKED m_LookDown
    pause DELAY_HALFSECOND
    playse 0x8 @ door open
    pause DELAY_HALFSECOND
    hidesprite LASTTALKED
    getplayerpos 0x4000 0x4001
    compare 0x4000 0x1D @ Above
    if lessthan _goto PlayerEntersFromLeft
    if greaterthan _goto PlayerEntersFromRight
    callasm FollowerMon_FollowDuringScript @ The following Pokemon walks along with the player
    applymovement PLAYER m_WalkDown
EnterShipCommon:
    pause DELAY_HALFSECOND
    playse 0x8 @ door open
    pause DELAY_HALFSECOND
    warp 3 9 0xFF 0xD 0x2A @ Dock, above captain
    waitstate
    release
    end

PlayerEntersFromLeft:
    callasm FollowerMon_FollowDuringScript @ The following Pokemon walks along with the player
    applymovement PLAYER m_WalkRight
    waitmovement PLAYER
    applymovement PLAYER m_LookDown
    goto EnterShipCommon

PlayerEntersFromRight:
    callasm FollowerMon_FollowDuringScript @ The following Pokemon walks along with the player
    applymovement PLAYER m_WalkLeft
    waitmovement PLAYER
    applymovement PLAYER m_LookDown
    goto EnterShipCommon

ChoseNotToGoToTheBattleFrontier:
    npcchatwithmovement gText_BattleFrontier_Captain_TsarvosaCityNo m_LookUp
    end

CaptainInSandbox:
    npcchatwithmovement gText_BattleFrontier_Captain_InBattleFrontierSandbox m_LookUp
    end

.global EventScript_BattleFrontier_SEPsychic
EventScript_BattleFrontier_SEPsychic:
    npcchat gText_BattleFrontier_SEPsychic
    end

.global EventScript_BattleFrontier_SEChanneler
EventScript_BattleFrontier_SEChanneler:
    npcchat gText_BattleFrontier_SEChanneler
    end

.global EventScript_BattleFrontier_SEWoman
EventScript_BattleFrontier_SEWoman:
    npcchat gText_BattleFrontier_SEWoman
    end

.global EventScript_BattleFrontier_SEAceTrainer
EventScript_BattleFrontier_SEAceTrainer:
    npcchat gText_BattleFrontier_SEAceTrainer
    end

.global EventScript_BattleFrontier_TowerBoy
EventScript_BattleFrontier_TowerBoy:
    npcchat gText_BattleFrontier_TowerBoy
    end

.global EventScript_BattleFrontier_TowerChild
EventScript_BattleFrontier_TowerChild:
    npcchatwithmovement gText_BattleFrontier_TowerChild m_LookUp
    end

.global EventScript_BattleFrontier_TowerRocker
EventScript_BattleFrontier_TowerRocker:
    npcchat gText_BattleFrontier_TowerRocker
    end

.global EventScript_BattleFrontier_QuarryHiker
EventScript_BattleFrontier_QuarryHiker:
    npcchat gText_BattleFrontier_QuarryHiker
    end

.global EventScript_BattleFrontier_QuarryBlackbelt
EventScript_BattleFrontier_QuarryBlackbelt:
    npcchatwithmovement gText_BattleFrontier_QuarryBlackbelt m_LookDown
    end

.global EventScript_BattleFrontier_NWOldWoman
EventScript_BattleFrontier_NWOldWoman:
    npcchat gText_BattleFrontier_NWOldWoman
    end

.global EventScript_BattleFrontier_NWBoy
EventScript_BattleFrontier_NWBoy:
    npcchat gText_BattleFrontier_NWBoy
    end

.global EventScript_BattleFrontier_NWFisherman
EventScript_BattleFrontier_NWFisherman:
    npcchat gText_BattleFrontier_NWFisherman
    end

.global EventScript_BattleFrontier_NWFatGuy
EventScript_BattleFrontier_NWFatGuy:
    npcchat gText_BattleFrontier_NWFatGuy
    end

.global EventScript_BattleFrontier_NEOldMan
EventScript_BattleFrontier_NEOldMan:
    npcchatwithmovement gText_BattleFrontier_NEOldMan m_LookDown
    end

.global EventScript_BattleFrontier_NEFisherman
EventScript_BattleFrontier_NEFisherman:
    npcchatwithmovement gText_BattleFrontier_NEFisherman m_LookLeft
    end

.global EventScript_BattleFrontier_NELittleBoy
EventScript_BattleFrontier_NELittleBoy:
    npcchat gText_BattleFrontier_NELittleBoy
    end

.global EventScript_BattleFrontier_NEBoy
EventScript_BattleFrontier_NEBoy:
    npcchat gText_BattleFrontier_NEBoy
    end

.global EventScript_BattleFrontier_NEBugCatcher
EventScript_BattleFrontier_NEBugCatcher:
    npcchatwithmovement gText_BattleFrontier_NEBugCatcher m_LookRight
    end

.global EventScript_BattleFrontier_SimPicknicker
EventScript_BattleFrontier_SimPicknicker:
    npcchat gText_BattleFrontier_SimPicknicker
    end

.global EventScript_BattleFrontier_SimScientist
EventScript_BattleFrontier_SimScientist:
    npcchatwithmovement gText_BattleFrontier_SimScientist m_LookDown
    end

.global EventScript_BattleFrontier_SimSuperNerd
EventScript_BattleFrontier_SimSuperNerd:
    npcchat gText_BattleFrontier_SimSuperNerd
    end

.global EventScript_BattleFrontier_FactoryWorker
EventScript_BattleFrontier_FactoryWorker:
    npcchatwithmovement gText_BattleFrontier_FactoryWorker m_LookDown
    end

.global EventScript_BattleFrontier_FactoryFatGuy
EventScript_BattleFrontier_FactoryFatGuy:
    npcchat gText_BattleFrontier_FactoryFatGuy
    end

.global EventScript_BattleFrontier_ObservatoryGirl
EventScript_BattleFrontier_ObservatoryGirl:
    npcchatwithmovement gText_BattleFrontier_ObservatoryGirl m_LookLeft
    end

.global EventScript_BattleFrontier_ObservatoryGentleman
EventScript_BattleFrontier_ObservatoryGentleman:
    npcchat gText_BattleFrontier_ObservatoryGentleman
    end

.global EventScript_BattleFrontier_ObservatoryCamper
EventScript_BattleFrontier_ObservatoryCamper:
    npcchatwithmovement gText_BattleFrontier_ObservatoryCamper m_LookUp
    end

.global SignScript_BattleFrontier_BattleTower
SignScript_BattleFrontier_BattleTower:
    msgbox gText_BattleFrontier_BattleTowerSign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleQuarry
SignScript_BattleFrontier_BattleQuarry:
    msgbox gText_BattleFrontier_BattleQuarrySign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleSands
SignScript_BattleFrontier_BattleSands:
    msgbox gText_BattleFrontier_BattleSandsSign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleIsle
SignScript_BattleFrontier_BattleIsle:
    msgbox gText_BattleFrontier_BattleIsleSign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleMaze
SignScript_BattleFrontier_BattleMaze:
    msgbox gText_BattleFrontier_BattleMazeSign MSG_SIGN
    end

.global SignScript_BattleFrontier_SWBattleSim
SignScript_BattleFrontier_SWBattleSim:
    msgbox gText_BattleFrontier_SE_BattleSimSign MSG_SIGN
    end

.global SignScript_BattleFrontier_SWBattleFrontierMarket
SignScript_BattleFrontier_SWBattleFrontierMarket:
    msgbox gText_BattleFrontier_SE_BattleFrontierMarketSign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleFactory
SignScript_BattleFrontier_BattleFactory:
    msgbox gText_BattleFrontier_BattleFactorySign MSG_SIGN
    end

.global SignScript_BattleFrontier_BattleObservatory
SignScript_BattleFrontier_BattleObservatory:
    msgbox gText_BattleFrontier_BattleObservatorySign MSG_SIGN
    end

@ ============================================================================
@ Battle Frontier Facility scripts
@
@ One shared attendant script drives every facility. A facility is identified only by
@ VAR_BATTLE_FACILITY_NUM, so the format choice, party entry, battle loop,
@ Continue/Rest/Give up prompts and records board below are all shared. The only
@ per-facility code sits behind the hooks dispatched from the "Per-facility hooks"
@ section, which is where each facility's own cutscene and movements live.
@
@ A run belongs to one facility/format pair, allowing every facility to hold onto
@ a paused streak that can be resumed at any time. The player is free to wanter while a
@ streak is paused.
@
@ Adding a facility is: an entry point that sets VAR_BATTLE_FACILITY_NUM and jumps to
@ BattleFrontier_Common_Attendant, a rules string with a case in
@ BattleFrontier_Common_FacilityRules, and a case in each per-facility hook it needs. See the
@ Battle Tower as a reference.
@ ============================================================================

@ enum BattleFacilities, from include/new/frontier.h
.equ IN_BATTLE_TOWER, 0x0
.equ IN_BATTLE_SANDS, 0x1
.equ IN_BATTLE_QUARRY, 0x2
.equ IN_BATTLE_SIM, 0x3
.equ IN_BATTLE_FACTORY, 0x4
.equ IN_BATTLE_OBSERVATORY, 0x5
.equ IN_BATTLE_ISLE, 0x6
.equ IN_BATTLE_MAZE, 0x7

@ enum FrontierStreakFormats
.equ FRONTIER_FORMAT_SINGLES, 0x0
.equ FRONTIER_FORMAT_DOUBLES, 0x1

@ enum FrontierChallengeStates
.equ FRONTIER_NONE, 0x0
.equ FRONTIER_ACTIVE, 0x1
.equ FRONTIER_RESTING, 0x2

@ enum FrontierOpponentKinds
.equ FRONTIER_OPPONENT_REGULAR, 0x0
.equ FRONTIER_OPPONENT_ACE, 0x1
.equ FRONTIER_OPPONENT_BRAIN, 0x2

@ Reserved trainer IDs, from include/new/frontier.h
.equ FRONTIER_BRAIN_TID, 0x397
.equ BATTLE_TOWER_SPECIAL_TID, 0x398
.equ BATTLE_TOWER_TID, 0x399

.equ VAR_BATTLE_FACILITY_NUM, 0x403A
.equ FLAG_GAME_CLEARED, 0x82C

.equ SPECIAL_SAVE_PLAYER_PARTY, 0x27
.equ SPECIAL_LOAD_PLAYER_PARTY, 0x28
.equ SPECIAL_CHOOSE_FRONTIER_TEAM, 0xF5
.equ SPECIAL_GENERATE_FACILITY_TRAINER, 0x52
.equ SPECIAL_LOAD_FRONTIER_INTRO_MESSAGE, 0x53
.equ SPECIAL_UPDATE_FACILITY_STREAK, 0x55
.equ SPECIAL_SHOW_FRONTIER_RECORDS, 0x57
.equ SPECIAL_MODIFY_TEAM_FOR_FRONTIER, 0x73
.equ SPECIAL_CHOOSE_PARTY_MON, 0x9F
.equ SPECIAL_LOAD_BATTLE_SIM_EFFECTS, 0x72
.equ PARTY_MENU_CANCELLED, 0x6

@ From include/constants/songs.h
.equ MUS_BIG_CELEBRATION, 0x10C
.equ MUS_CELEBRATION, 0x10D
.equ MUS_FAILED, 0x10E

.equ STREAK_INCREMENT, 0x0
.equ STREAK_RESET, 0x1

@ Indices into gScrollingSets in src/scripting.c
.equ MULTICHOICE_SET_FRONTIER_MUSIC, 0x15
.equ MULTICHOICE_SET_FRONTIER_BACKGROUND, 0x16
.equ SPECIAL_SCROLLING_MULTICHOICE, 0x158

@ Var8000 value that makes trainerbattle9 continue the script after a loss (no white out)
.equ CONTINUE_AFTER_LOSS, 0xFEFE
.equ VAR_DYNAMIC_OW_SPRITE, 0x5029

@ Each battle facilities key NPC IDs
.equ BATTLE_TOWER_ATTENDANT, 0x1
.equ BATTLE_TOWER_OPPONENT, 0x2
.equ BATTLE_SANDS_ATTENDANT, 0x1
.equ BATTLE_SANDS_OPPONENT, 0x2
.equ BATTLE_QUARRY_ATTENDANT, 0x1
.equ BATTLE_QUARRY_OPPONENT, 0x2
.equ BATTLE_SIM_ATTENDANT, 0x1
.equ BATTLE_SIM_OPPONENT, 0x2
.equ BATTLE_FACTORY_ATTENDANT, 0x1
.equ BATTLE_FACTORY_OPPONENT, 0x2
.equ BATTLE_ISLE_ATTENDANT, 0x1
.equ BATTLE_ISLE_OPPONENT, 0x2
.equ BATTLE_MAZE_ATTENDANT, 0x5
.equ BATTLE_MAZE_OPPONENT, 0x6
.equ BATTLE_OBSERVATORY_ATTENDANT, 0x1
.equ BATTLE_OBSERVATORY_OPPONENT, 0x2

@ ============================================================================
@ Per-facility entry points
@ ============================================================================

.global EventScript_BattleFrontier_TowerAttendant
EventScript_BattleFrontier_TowerAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_TOWER
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_QuarryAttendant
EventScript_BattleFrontier_QuarryAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_QUARRY
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_SandsAttendant
EventScript_BattleFrontier_SandsAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_SANDS
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_IsleAttendant
EventScript_BattleFrontier_IsleAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_ISLE
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_MazeAttendant
EventScript_BattleFrontier_MazeAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_MAZE
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_SimAttendant
EventScript_BattleFrontier_SimAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_SIM
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_FactoryAttendant
EventScript_BattleFrontier_FactoryAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_FACTORY
    goto BattleFrontier_Common_Attendant

.global EventScript_BattleFrontier_ObservatoryAttendant
EventScript_BattleFrontier_ObservatoryAttendant:
    setvar VAR_BATTLE_FACILITY_NUM IN_BATTLE_OBSERVATORY
    goto BattleFrontier_Common_Attendant

@ ============================================================================
@ Shared attendant flow
@ ============================================================================

BattleFrontier_Common_Attendant:
    lock
    faceplayer
    @ Must run before anything reads a streak or a run's state.
    callasm FrontierChallenge_InitDataIfNeeded
    goto BattleFrontier_Common_LobbyMenu

@ Every way out of the attendant goes through here, so nothing can leave the overworld with
@ FLAG_BATTLE_FACILITY still set - see FrontierChallenge_ClearFacilityVars.
BattleFrontier_Common_Exit:
    callasm FrontierChallenge_ClearFacilityVars
    goto End

BattleFrontier_Common_LobbyMenu:
    callasm FrontierChallenge_BufferFacilityInfo
    msgbox gText_BattleFrontier_Welcome MSG_KEEPOPEN
    multichoiceoption gText_BattleFrontier_ChoiceChallenge 0
    multichoiceoption gText_BattleFrontier_ChoiceRules 1
    multichoiceoption gText_BattleFrontier_ChoiceRecords 2
    multichoiceoption gText_BattleFrontier_ChoiceBackground 3
    multichoiceoption gText_BattleFrontier_ChoiceMusic 4
    multichoiceoption gText_BattleFrontier_ChoiceLeave 5
    multichoice 0x0 0x0 SIX_MULTICHOICE_OPTIONS FALSE
    switch LASTRESULT
    case 0, BattleFrontier_Common_ChooseFormat
    case 1, BattleFrontier_Common_Rules
    case 2, BattleFrontier_Common_Records
    case 3, BattleFrontier_Common_Background
    case 4, BattleFrontier_Common_Music
    goto BattleFrontier_Common_Farewell

BattleFrontier_Common_Farewell:
    msgbox gText_BattleFrontier_Farewell MSG_NORMAL
    applymovement LASTTALKED m_LookDown
    goto BattleFrontier_Common_Exit

@ ============================================================================
@ Rules and records
@ ============================================================================

@ Prompt for Frontier (common) rules or Facility-specific
BattleFrontier_Common_Rules:
    callasm FrontierChallenge_BufferFacilityInfo
    msgbox gText_BattleFrontier_RulesPrompt MSG_KEEPOPEN
    multichoiceoption gText_BattleFrontier_ChoiceFrontierRules 0
    multichoiceoption gText_BattleFrontier_ChoiceFacilityRules 1
    multichoiceoption gText_BattleFrontier_ChoiceCancel 2
    multichoice 0x0 0x0 THREE_MULTICHOICE_OPTIONS FALSE
    switch LASTRESULT
    case 0, BattleFrontier_Common_FrontierRules
    case 1, BattleFrontier_Common_FacilityRules
    goto BattleFrontier_Common_LobbyMenu

BattleFrontier_Common_FrontierRules:
    msgbox gText_BattleFrontier_CommonRules MSG_KEEPOPEN
    goto BattleFrontier_Common_Rules

@ A facility with no case here shows nothing at all, so every facility owes this switch a line.
BattleFrontier_Common_FacilityRules:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_Rules, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_Rules, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_Rules, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_Rules, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_Rules, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_Rules, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_Rules, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_Rules, _call
    goto BattleFrontier_Common_Rules

BattleFrontier_Tower_Rules:
    msgbox gText_BattleFrontier_TowerRules MSG_KEEPOPEN
    return

BattleFrontier_Sands_Rules:
    msgbox gText_BattleFrontier_SandsRules MSG_KEEPOPEN
    return

BattleFrontier_Quarry_Rules:
    msgbox gText_BattleFrontier_QuarryRules MSG_KEEPOPEN
    return

BattleFrontier_Sim_Rules:
    msgbox gText_BattleFrontier_SimRules MSG_KEEPOPEN
    return

BattleFrontier_Factory_Rules:
    msgbox gText_BattleFrontier_FactoryRules MSG_KEEPOPEN
    return

BattleFrontier_Maze_Rules:
    msgbox gText_BattleFrontier_MazeRules MSG_KEEPOPEN
    return

BattleFrontier_Isle_Rules:
    msgbox gText_BattleFrontier_IsleRules MSG_KEEPOPEN
    return

BattleFrontier_Observatory_Rules:
    msgbox gText_BattleFrontier_ObservatoryRules MSG_KEEPOPEN
    return

BattleFrontier_Common_Records:
    special SPECIAL_SHOW_FRONTIER_RECORDS
    waitstate
    goto BattleFrontier_Common_LobbyMenu

@ ============================================================================
@ Battle background
@ ============================================================================

BattleFrontier_Common_Background:
    callasm FrontierChallenge_BufferBattleBackgroundName
    msgbox gText_BattleFrontier_ChooseBackground MSG_KEEPOPEN
    setvar SCROLL_MULTICHOICE_NUM MULTICHOICE_SET_FRONTIER_BACKGROUND
    setvar SCROLL_MULTICHOICE_HEIGHT 0x6
    setvar 0x8004 0x0 @ Always 0, so the menu cleans itself up when called again
    special SPECIAL_SCROLLING_MULTICHOICE
    waitstate
    copyvar 0x8000 LASTRESULT
    callasm FrontierChallenge_SetBattleBackground
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_LobbyMenu
    msgbox gText_BattleFrontier_BackgroundChosen MSG_KEEPOPEN
    goto BattleFrontier_Common_LobbyMenu

@ ============================================================================
@ Battle music
@ ============================================================================

BattleFrontier_Common_Music:
    callasm FrontierChallenge_BufferBattleMusicName
    msgbox gText_BattleFrontier_ChooseMusic MSG_KEEPOPEN
    setvar SCROLL_MULTICHOICE_NUM MULTICHOICE_SET_FRONTIER_MUSIC
    setvar SCROLL_MULTICHOICE_HEIGHT 0x6
    setvar 0x8004 0x0 @ Always 0, so the menu cleans itself up when called again
    special SPECIAL_SCROLLING_MULTICHOICE
    waitstate
    copyvar 0x8000 LASTRESULT
    callasm FrontierChallenge_SetBattleMusic
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_LobbyMenu
    msgbox gText_BattleFrontier_MusicChosen MSG_KEEPOPEN
    goto BattleFrontier_Common_LobbyMenu

@ ============================================================================
@ Starting a challenge
@ ============================================================================

@ Each challenge is facility/format specific (e.x. Battle Tower Singles & Battle Tower Doubles)
BattleFrontier_Common_ChooseFormat:
    callasm FrontierChallenge_BufferFacilityInfo
    msgbox gText_BattleFrontier_ChooseFormat MSG_KEEPOPEN
    multichoiceoption gText_BattleFrontier_ChoiceSingles 0
    multichoiceoption gText_BattleFrontier_ChoiceDoubles 1
    multichoiceoption gText_BattleFrontier_ChoiceCancel 2
    @ Handle format multichoice text for runs that are in progress
    setvar 0x8000 FRONTIER_FORMAT_SINGLES
    callasm FrontierChallenge_IsFormatPaused
    compare LASTRESULT TRUE
    if equal _call BattleFrontier_Common_LabelSinglesOnHold
    setvar 0x8000 FRONTIER_FORMAT_DOUBLES
    callasm FrontierChallenge_IsFormatPaused
    compare LASTRESULT TRUE
    if equal _call BattleFrontier_Common_LabelDoublesOnHold
    multichoice 0x0 0x0 THREE_MULTICHOICE_OPTIONS FALSE
    switch LASTRESULT
    case 0, BattleFrontier_Common_FormatSingles
    case 1, BattleFrontier_Common_FormatDoubles
    goto BattleFrontier_Common_LobbyMenu

BattleFrontier_Common_LabelSinglesOnHold:
    multichoiceoption gText_BattleFrontier_ChoiceSinglesOnHold 0
    return

BattleFrontier_Common_LabelDoublesOnHold:
    multichoiceoption gText_BattleFrontier_ChoiceDoublesOnHold 1
    return

BattleFrontier_Common_FormatSingles:
    setvar 0x8000 FRONTIER_FORMAT_SINGLES
    goto BattleFrontier_Common_FormatChosen

BattleFrontier_Common_FormatDoubles:
    setvar 0x8000 FRONTIER_FORMAT_DOUBLES
    goto BattleFrontier_Common_FormatChosen

@ Load the format so the party selection screen can prompt for the right number of pokemon (3 vs 4)
BattleFrontier_Common_FormatChosen:
    callasm FrontierChallenge_LoadFacilityVars
    callasm FrontierChallenge_GetState
    compare LASTRESULT FRONTIER_RESTING
    if equal _goto BattleFrontier_Common_RunOnHold
    goto BattleFrontier_Common_BeginChallenge

BattleFrontier_Common_BeginChallenge:
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_BufferNumMonsToEnter
    compare VAR_BATTLE_FACILITY_NUM IN_BATTLE_MAZE
    if equal _goto BattleFrontier_Common_ConfirmRandomTeamChallenge
    compare VAR_BATTLE_FACILITY_NUM IN_BATTLE_FACTORY
    if equal _goto BattleFrontier_Common_ConfirmRentalChallenge
    msgbox gText_BattleFrontier_ConfirmChallenge MSG_YESNO
    goto BattleFrontier_Common_ChallengeConfirmed

@ The Battle Factory lays out a pool of six and asks the player to cut it down to a team
BattleFrontier_Common_ConfirmRentalChallenge:
    msgbox gText_BattleFrontier_ConfirmChallengeRental MSG_YESNO
    goto BattleFrontier_Common_ChallengeConfirmed

@ The Battle Maze doesn't ask the player to bring, or even to pick, their own team
BattleFrontier_Common_ConfirmRandomTeamChallenge:
    msgbox gText_BattleFrontier_ConfirmChallengeRandom MSG_YESNO

BattleFrontier_Common_ChallengeConfirmed:
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Common_LobbyMenu
    call BattleFrontier_Common_EnterTeam
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_LobbyMenu
    callasm FrontierChallenge_Begin
    goto BattleFrontier_Common_StartRun

@ The last steps before a run's first battle, shared by a new run and one picked back up.
@ The order of these three is load-bearing and must not be shuffled:
@
@   - the save must occur while gPlayerParty still is the player's real team. Saving
@     serialises gPlayerParty into SaveBlock1.playerParty, effectively replacing their party
@     with the level 50 normalized copy.
@   - the modifier override has to follow the save, so the player's preferred modifiers
@     remain set in the save file - see FrontierChallenge_OverrideGameModifiers.
@   - loading the entered team goes last, because replacing the party is exactly what it does.
BattleFrontier_Common_StartRun:
    call BattleFrontier_Common_CommitRun
    callasm FrontierChallenge_OverrideGameModifiers
    call BattleFrontier_Common_LoadEnteredTeam
    call BattleFrontier_Common_EnterBattlePosition @ After CommitRun's save, so a reset returns the player to the lobby
    goto BattleFrontier_Common_BattleLoop

BattleFrontier_Common_LoadEnteredTeam:
    callasm FrontierChallenge_IsRentalFacility
    compare LASTRESULT TRUE
    if equal _goto BattleFrontier_Common_LoadRentedTeam
    special SPECIAL_MODIFY_TEAM_FOR_FRONTIER
    return

BattleFrontier_Common_LoadRentedTeam:
    callasm FrontierChallenge_RestoreRentalTeam
    return

@ Handles both a new run and a resumed run.
@ The run is set to ACTIVE in the player save so FrontierChallenge_InitDataIfNeeded will cancel
@ its streak if the player soft resets to try and game the randomized trainers.
BattleFrontier_Common_CommitRun:
    callasm FrontierChallenge_NeedsCommitting
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_CommitRunDone
    msgbox gText_BattleFrontier_ResumeWarning MSG_KEEPOPEN
    callasm FrontierChallenge_Commit
    callasm FrontierChallenge_ClearFacilityVars
    callasm FrontierChallenge_ForceSave
    waitstate
    callasm FrontierChallenge_SetFacilityFlag

BattleFrontier_Common_CommitRunDone:
    return

@ Backs up the real party, has the player pick their entered team, then puts the real
@ party back so sp073 can build the level-adjusted copies from the chosen slots.
@ Returns FALSE if the player backed out.
BattleFrontier_Common_EnterTeam:
    special SPECIAL_SAVE_PLAYER_PARTY
    compare VAR_BATTLE_FACILITY_NUM IN_BATTLE_MAZE
    if equal _goto BattleFrontier_Common_EnterTeamRolled
    compare VAR_BATTLE_FACILITY_NUM IN_BATTLE_FACTORY
    if equal _goto BattleFrontier_Common_EnterTeamRented
    msgbox gText_BattleFrontier_ChooseTeam MSG_KEEPOPEN
    special SPECIAL_CHOOSE_FRONTIER_TEAM
    waitstate
    callasm FrontierChallenge_DidChooseTeam
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_EnterTeamCancelled
    special SPECIAL_LOAD_PLAYER_PARTY
    setvar LASTRESULT TRUE
    return

BattleFrontier_Common_EnterTeamCancelled:
    setvar LASTRESULT FALSE
    return

@ The player rents a party for the Battle Factory using gPlayerParty to present options,
@ so every exit path has to put the real party back.
BattleFrontier_Common_EnterTeamRented:
    callasm FrontierChallenge_GenerateRentalPool
    msgbox gText_BattleFrontier_FactoryChooseRentals MSG_KEEPOPEN
    special SPECIAL_CHOOSE_FRONTIER_TEAM
    waitstate
    callasm FrontierChallenge_DidChooseTeam
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_EnterTeamRentedCancelled
    callasm FrontierChallenge_StoreRentalPoolChoice
    special SPECIAL_LOAD_PLAYER_PARTY
    setvar LASTRESULT TRUE
    return

BattleFrontier_Common_EnterTeamRentedCancelled:
    special SPECIAL_LOAD_PLAYER_PARTY @ Unlike the normal path, the pool is live in gPlayerParty
    callasm FrontierChallenge_DiscardRentalPool @ Nothing was rented, so clear it from the save file
    setvar LASTRESULT FALSE
    return

@ The Battle Maze picks a random team so we skip the party selection.
@ The player's party is still saved & restored.
BattleFrontier_Common_EnterTeamRolled:
    setvar LASTRESULT TRUE
    return

@ ============================================================================
@ Battle loop
@ ============================================================================

BattleFrontier_Common_BattleLoop:
    call BattleFrontier_Common_PerBattleSetup
    callasm FrontierChallenge_SetUpNextOpponent
    special2 LASTRESULT SPECIAL_GENERATE_FACILITY_TRAINER
    copyvar VAR_DYNAMIC_OW_SPRITE LASTRESULT
    call BattleFrontier_Common_OpponentArrives
    setvar 0x8000 0x0
    special SPECIAL_LOAD_FRONTIER_INTRO_MESSAGE
    callstd MSG_KEEPOPEN @ Prints the line sp053 left in gLoadPointer
    callasm FrontierChallenge_RestoreTextColour
    call BattleFrontier_Common_PreBattlePrompt
    callasm FrontierChallenge_GetNextOpponentKind
    compare LASTRESULT FRONTIER_OPPONENT_ACE
    if equal _goto BattleFrontier_Common_BattleSpecialTrainer
    compare LASTRESULT FRONTIER_OPPONENT_BRAIN
    if equal _goto BattleFrontier_Common_BattleFrontierBrain
    setvar 0x8000 CONTINUE_AFTER_LOSS
    trainerbattle9 0x9 BATTLE_TOWER_TID 0x0 gText_BattleFrontier_OpponentDefeated gText_BattleFrontier_OpponentVictorious
    goto BattleFrontier_Common_BattleEnded

BattleFrontier_Common_BattleSpecialTrainer:
    setvar 0x8000 CONTINUE_AFTER_LOSS
    trainerbattle9 0x9 BATTLE_TOWER_SPECIAL_TID 0x0 gText_BattleFrontier_OpponentDefeated gText_BattleFrontier_OpponentVictorious
    goto BattleFrontier_Common_BattleEnded

BattleFrontier_Common_BattleFrontierBrain:
    setvar 0x8000 CONTINUE_AFTER_LOSS
    trainerbattle9 0x9 FRONTIER_BRAIN_TID 0x0 gText_BattleFrontier_OpponentDefeated gText_BattleFrontier_OpponentVictorious
    goto BattleFrontier_Common_BattleEnded

BattleFrontier_Common_BattleEnded:
    call BattleFrontier_Common_PostBattleReset
    setvar 0x8000 0x0
    callasm FrontierChallenge_DidPlayerWin
    compare LASTRESULT TRUE
    if notequal _goto BattleFrontier_Common_Loss
    goto BattleFrontier_Common_Win

@ Once per run, as it starts. Both a new run and one picked back up come through here.
BattleFrontier_Common_EnterBattlePosition:
    special 0xAF @ Dismount bike and put the following Pokemon away; it stays in the lobby otherwise
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_EnterBattlePosition, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_EnterBattlePosition, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_EnterBattlePosition, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_EnterBattlePosition, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_EnterBattlePosition, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_EnterBattlePosition, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_EnterBattlePosition, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_EnterBattlePosition, _call
    return

@ Before every battle. Sim randomizes its field effects here (special 0x72), Factory swaps the team.
@ The Maze deals a new team and has the player choose a path.
BattleFrontier_Common_PerBattleSetup:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_PerBattleSetup, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_PerBattleSetup, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_PerBattleSetup, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_PerBattleSetup, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_PerBattleSetup, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_PerBattleSetup, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_PerBattleSetup, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_PerBattleSetup, _call
    return

BattleFrontier_Common_OpponentArrives:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_OpponentArrives, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_OpponentArrives, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_OpponentArrives, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_OpponentArrives, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_OpponentArrives, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_OpponentArrives, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_OpponentArrives, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_OpponentArrives, _call
    return

@ Between the opponent's intro line and the battle. The Observatory reveals both teams here,
@ because it needs the opponent picked and standing there before either side commits to a Pokemon.
BattleFrontier_Common_PreBattlePrompt:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_PreBattlePrompt, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_PreBattlePrompt, _call
    return

BattleFrontier_Common_PostBattleReset:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_PostBattleReset, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_PostBattleReset, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_PostBattleReset, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_PostBattleReset, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_PostBattleReset, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_PostBattleReset, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_PostBattleReset, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_PostBattleReset, _call
    return

BattleFrontier_Common_LeaveBattlePosition:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_TOWER, BattleFrontier_Tower_LeaveBattlePosition, _call
    case IN_BATTLE_SANDS, BattleFrontier_Sands_LeaveBattlePosition, _call
    case IN_BATTLE_QUARRY, BattleFrontier_Quarry_LeaveBattlePosition, _call
    case IN_BATTLE_SIM, BattleFrontier_Sim_LeaveBattlePosition, _call
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_LeaveBattlePosition, _call
    case IN_BATTLE_MAZE, BattleFrontier_Maze_LeaveBattlePosition, _call
    case IN_BATTLE_ISLE, BattleFrontier_Isle_LeaveBattlePosition, _call
    case IN_BATTLE_OBSERVATORY, BattleFrontier_Observatory_LeaveBattlePosition, _call
    return

@ These three MUST stay MSG_KEEPOPEN. The opponent is already walking offscreen, and MSG_NORMAL ends
@ in a release call that would destroy the task for the opponent's movement, resulting in a soft crash!
BattleFrontier_Common_CommentOnResult:
    callasm FrontierChallenge_DidPlayerWin
    compare LASTRESULT TRUE
    if notequal _goto BattleFrontier_Common_CommentOnLoss
    callasm FrontierChallenge_GetNextOpponentKind
    compare LASTRESULT FRONTIER_OPPONENT_REGULAR
    if notequal _goto BattleFrontier_Common_CommentOnMilestoneWin
    fanfare MUS_CELEBRATION
    msgbox gText_BattleFrontier_AttendantWin MSG_KEEPOPEN
    return

BattleFrontier_Common_CommentOnMilestoneWin:
    fanfare MUS_BIG_CELEBRATION
    msgbox gText_BattleFrontier_AttendantWinMilestone MSG_KEEPOPEN
    return

BattleFrontier_Common_CommentOnLoss:
    fanfare MUS_FAILED
    msgbox gText_BattleFrontier_AttendantLoss MSG_KEEPOPEN
    return

@ ----------------------------------------------------------------------------
@ Battle Tower Movements
@ ----------------------------------------------------------------------------
BattleFrontier_Tower_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    applymovement PLAYER m_BattleTower_PlayerToBattlePosition
    applymovement BATTLE_TOWER_ATTENDANT m_BattleTower_AttendantToBattlePosition
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Tower_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_TOWER_ATTENDANT m_LookRight
    return

BattleFrontier_Tower_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_TOWER_OPPONENT
    applymovement BATTLE_TOWER_OPPONENT m_BattleTower_OpponentToBattlePosition
    waitmovement ALLEVENTS
    return

BattleFrontier_Tower_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_TOWER_ATTENDANT m_LookUp
    applymovement BATTLE_TOWER_OPPONENT m_BattleTower_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_TOWER_OPPONENT
    return

BattleFrontier_Tower_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleTower_PlayerToLobby
    applymovement BATTLE_TOWER_ATTENDANT m_BattleTower_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleTower_PlayerToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, walk_left, walk_left, look_right, end_m
m_BattleTower_AttendantToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, pause_long, pause_long, walk_left, walk_left, look_right, end_m
m_BattleTower_OpponentToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_right, walk_right, walk_right, look_left, end_m
m_BattleTower_OpponentLeaves: .byte walk_left, walk_left, walk_left, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleTower_PlayerToLobby: .byte walk_right, walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, look_up, end_m
m_BattleTower_AttendantToLobby: .byte walk_right, walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_left, look_right, pause_long, walk_right, walk_down, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Sands Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Sands_EnterBattlePosition:
    msgbox gText_BattleFrontier_SandsLeadToArena MSG_NORMAL
    getplayerpos 0x8004 0x8005
    compare 0x8005 34 @ Above attendant
    if equal _goto BattleFrontier_Sands_EnterBattlePositionFromNorth
    applymovement PLAYER m_BattleSands_PlayerToArenaFromSouth
    goto BattleFrontier_Sands_EnterBattlePositionAttendant

BattleFrontier_Sands_EnterBattlePositionFromNorth:
    applymovement PLAYER m_BattleSands_PlayerToArenaFromNorth

BattleFrontier_Sands_EnterBattlePositionAttendant:
    applymovement BATTLE_SANDS_ATTENDANT m_BattleSands_AttendantToArena
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Sands_PerBattleSetup:
    applymovement PLAYER m_LookLeft
    applymovement BATTLE_SANDS_ATTENDANT m_LookLeft
    return

BattleFrontier_Sands_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_SANDS_OPPONENT
    applymovement BATTLE_SANDS_OPPONENT m_BattleSands_OpponentToArena
    waitmovement ALLEVENTS
    return

BattleFrontier_Sands_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_SANDS_ATTENDANT m_LookUp
    applymovement BATTLE_SANDS_OPPONENT m_BattleSands_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_SANDS_OPPONENT
    return

BattleFrontier_Sands_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleSands_PlayerToLobby
    applymovement BATTLE_SANDS_ATTENDANT m_BattleSands_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleSands_PlayerToArenaFromSouth: .byte walk_left, walk_left, walk_left, look_left, end_m
m_BattleSands_PlayerToArenaFromNorth: .byte walk_left, walk_left, walk_down, walk_down, walk_left, look_left, end_m
m_BattleSands_AttendantToArena: .byte walk_down, walk_left, walk_left, walk_down, walk_left, look_left, end_m
m_BattleSands_OpponentToArena: .byte walk_right, walk_right, walk_right, walk_right, walk_right, look_right, end_m
m_BattleSands_OpponentLeaves: .byte walk_left, walk_left, walk_left, walk_left, walk_left, end_m
m_BattleSands_PlayerToLobby: .byte pause_long, look_right, pause_long, walk_right, walk_right, walk_right, look_up, end_m
m_BattleSands_AttendantToLobby: .byte walk_right, walk_up, walk_right, walk_right, walk_up, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Quarry Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Quarry_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    applymovement PLAYER m_BattleQuarry_PlayerToPit
    applymovement BATTLE_QUARRY_ATTENDANT m_BattleQuarry_AttendantToPit
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight_2
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Quarry_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_QUARRY_ATTENDANT m_LookRight
    return

BattleFrontier_Quarry_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_QUARRY_OPPONENT
    applymovement BATTLE_QUARRY_OPPONENT m_BattleQuarry_OpponentToPit
    waitmovement ALLEVENTS
    return

BattleFrontier_Quarry_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_QUARRY_ATTENDANT m_LookUp
    applymovement BATTLE_QUARRY_OPPONENT m_BattleQuarry_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_QUARRY_OPPONENT
    return

BattleFrontier_Quarry_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft_2
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleQuarry_PlayerToLobby
    applymovement BATTLE_QUARRY_ATTENDANT m_BattleQuarry_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleQuarry_PlayerToPit: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, walk_left, look_right, end_m
m_BattleQuarry_AttendantToPit: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, pause_long, pause_long, walk_left, look_right, end_m
m_BattleQuarry_OpponentToPit: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_right, walk_right, look_left, end_m
m_BattleQuarry_OpponentLeaves: .byte walk_left, walk_left, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleQuarry_PlayerToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, look_up, end_m
m_BattleQuarry_AttendantToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_down, walk_left, look_right, pause_long, walk_right, walk_down, walk_down, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Sim Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Sim_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    applymovement PLAYER m_BattleSim_PlayerToStage
    applymovement BATTLE_SIM_ATTENDANT m_BattleSim_AttendantToStage
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight_2
    waitmovement CAMERA
    special CAMERA_END
    return

@ sp072 adds one effect per call, describes it in gStringVarC and returns TRUE once the
@ streak's quota is full, so the roll has to be a loop rather than a single call.
@ It can trigger weather which needs to be set & reset here for overworld effects
BattleFrontier_Sim_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_SIM_ATTENDANT m_LookRight
    resetweather
    msgbox gText_BattleFrontier_SimCalibrating MSG_KEEPOPEN

BattleFrontier_Sim_RollEffect:
    special SPECIAL_LOAD_BATTLE_SIM_EFFECTS
    compare LASTRESULT TRUE
    if equal _goto BattleFrontier_Sim_RollEffectsDone
    msgbox gText_BattleFrontier_SimEffectRolled MSG_KEEPOPEN
    goto BattleFrontier_Sim_RollEffect

BattleFrontier_Sim_RollEffectsDone:
    doweather
    return

BattleFrontier_Sim_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_SIM_OPPONENT
    applymovement BATTLE_SIM_OPPONENT m_BattleSim_OpponentToStage
    waitmovement ALLEVENTS
    return

BattleFrontier_Sim_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_SIM_ATTENDANT m_LookUp
    applymovement BATTLE_SIM_OPPONENT m_BattleSim_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_SIM_OPPONENT
    return

@ The run is over, so the last battle's simulated weather gets torn down here rather than
@ being left running over the salon.
BattleFrontier_Sim_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    resetweather
    doweather
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft_2
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleSim_PlayerToLobby
    applymovement BATTLE_SIM_ATTENDANT m_BattleSim_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleSim_PlayerToStage: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, walk_left, walk_left, look_right, end_m
m_BattleSim_AttendantToStage: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, pause_long, pause_long, walk_left, walk_left, look_right, end_m
m_BattleSim_OpponentToStage: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_right, walk_right, look_left, end_m
m_BattleSim_OpponentLeaves: .byte walk_left, walk_left, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleSim_PlayerToLobby: .byte walk_right, walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, look_up, end_m
m_BattleSim_AttendantToLobby: .byte walk_right, walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_left, look_right, pause_long, walk_right, walk_down, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Factory Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Factory_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    applymovement PLAYER m_BattleFactory_PlayerToBattlePosition
    applymovement BATTLE_FACTORY_ATTENDANT m_BattleFactory_AttendantToBattlePosition
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight_2
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Factory_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_FACTORY_ATTENDANT m_LookRight
    return

BattleFrontier_Factory_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_FACTORY_OPPONENT
    applymovement BATTLE_FACTORY_OPPONENT m_BattleFactory_OpponentToBattlePosition
    waitmovement ALLEVENTS
    return

BattleFrontier_Factory_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_FACTORY_ATTENDANT m_LookUp
    applymovement BATTLE_FACTORY_OPPONENT m_BattleFactory_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_FACTORY_OPPONENT
    return

BattleFrontier_Factory_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft_2
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleFactory_PlayerToLobby
    applymovement BATTLE_FACTORY_ATTENDANT m_BattleFactory_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ The player can swap a Pokemon for their opponents after each battle.
@ This uses 2 party select screens to show the player's rented party and their opponent's
BattleFrontier_Factory_OfferSwap:
    msgbox gText_BattleFrontier_FactorySwapPrompt MSG_YESNO
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Factory_SwapDeclined

BattleFrontier_Factory_SwapChooseOwn:
    msgbox gText_BattleFrontier_FactorySwapChooseOwn MSG_KEEPOPEN
    callasm FrontierChallenge_BeginSwapScreenOwn @ Puts Summary and Give on the screen in place of the field moves
    special SPECIAL_CHOOSE_PARTY_MON
    waitstate
    callasm FrontierChallenge_EndSwapScreen
    compare 0x8004 PARTY_MENU_CANCELLED
    if greaterorequal _goto BattleFrontier_Factory_SwapDeclined
    callasm FrontierChallenge_LoadOpponentTeamForSwap @ Captures 0x8004 before the opponent's team reuses it
    msgbox gText_BattleFrontier_FactorySwapChooseTheirs MSG_KEEPOPEN
    callasm FrontierChallenge_BeginSwapScreenOpponent
    special SPECIAL_CHOOSE_PARTY_MON
    waitstate
    callasm FrontierChallenge_EndSwapScreen
    compare 0x8004 PARTY_MENU_CANCELLED
    if greaterorequal _goto BattleFrontier_Factory_SwapCancelled
    callasm FrontierChallenge_ApplySwap
    compare LASTRESULT FALSE @ The swap was cancelled, ask again
    if equal _goto BattleFrontier_Factory_SwapCancelled
    msgbox gText_BattleFrontier_FactorySwapDone MSG_KEEPOPEN
    return

@ Backed out of the second screen; restore the player's rented for displaying again
BattleFrontier_Factory_SwapCancelled:
    callasm FrontierChallenge_RestoreRentalTeam
    goto BattleFrontier_Factory_SwapChooseOwn

BattleFrontier_Factory_SwapDeclined:
    msgbox gText_BattleFrontier_FactorySwapDeclined MSG_KEEPOPEN
    return

@ Movements
m_BattleFactory_PlayerToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, walk_left, look_right, end_m
m_BattleFactory_AttendantToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, pause_long, pause_long, walk_left, look_right, end_m
m_BattleFactory_OpponentToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_right, walk_right, look_left, end_m
m_BattleFactory_OpponentLeaves: .byte walk_left, walk_left, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleFactory_PlayerToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, look_up, end_m
m_BattleFactory_AttendantToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_left, look_right, pause_long, walk_right, walk_down, walk_down, walk_down, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Maze Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Maze_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    getplayerpos 0x8004 0x8005
    compare 0x8005 35 @ Beside the attendant rather than below them
    if equal _goto BattleFrontier_Maze_EnterBattlePositionFromEast
    applymovement PLAYER m_BattleMaze_PlayerToArenaFromSouth
    applymovement BATTLE_MAZE_ATTENDANT m_BattleMaze_AttendantToArena
    goto BattleFrontier_Maze_EnterBattlePositionCamera

BattleFrontier_Maze_EnterBattlePositionFromEast:
    applymovement PLAYER m_BattleMaze_PlayerToArenaFromEast
    applymovement BATTLE_MAZE_ATTENDANT m_BattleMaze_AttendantToArena

BattleFrontier_Maze_EnterBattlePositionCamera:
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight
    waitmovement CAMERA
    special CAMERA_END
    return

@ Pick a team before showing routes so players can make informed decisions
BattleFrontier_Maze_PerBattleSetup:
    callasm FrontierChallenge_RollMazeForks
    msgbox gText_BattleFrontier_MazeChoosePath MSG_KEEPOPEN
    callasm OpenMazeForkScreen
    waitstate
    applymovement PLAYER m_LookRight
    applymovement BATTLE_MAZE_ATTENDANT m_LookRight
    return

@ After sp052 has picked the trainer, which the team builder reads
BattleFrontier_Maze_PreBattlePrompt:
    callasm FrontierChallenge_BuildMazeOpponent
    return

BattleFrontier_Maze_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_MAZE_OPPONENT
    applymovement BATTLE_MAZE_OPPONENT m_BattleMaze_OpponentToArena
    waitmovement ALLEVENTS
    return

BattleFrontier_Maze_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_MAZE_ATTENDANT m_LookUp
    applymovement BATTLE_MAZE_OPPONENT m_BattleMaze_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_MAZE_OPPONENT
    return

BattleFrontier_Maze_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleMaze_PlayerToLobby
    applymovement BATTLE_MAZE_ATTENDANT m_BattleMaze_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleMaze_PlayerToArenaFromEast: .byte walk_down, walk_down, pause_long, pause_long, walk_right, walk_right, end_m
m_BattleMaze_PlayerToArenaFromSouth: .byte walk_down, walk_right, pause_long, pause_long, walk_right, walk_right, end_m
m_BattleMaze_AttendantToArena: .byte walk_down, walk_down, walk_down, walk_right, walk_right, walk_right, end_m
m_BattleMaze_OpponentToArena: .byte walk_left, walk_left, walk_left, walk_left, walk_left, look_left, end_m
m_BattleMaze_OpponentLeaves: .byte walk_right, walk_right, walk_right, walk_right, walk_right, end_m
m_BattleMaze_PlayerToLobby: .byte walk_left, walk_left, pause_long, pause_long, walk_left, walk_up, end_m
m_BattleMaze_AttendantToLobby: .byte walk_left, walk_left, walk_left, walk_up, walk_up, walk_up, look_down, end_m

@ ----------------------------------------------------------------------------
@ Battle Isle Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Isle_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    getplayerpos 0x8004 0x8005
    compare 0x8005 14 @ Above the attendant
    if equal _goto BattleFrontier_Isle_EnterBattlePositionFromNorth
    compare 0x8005 16 @ Below the attendant
    if equal _goto BattleFrontier_Isle_EnterBattlePositionFromSouth
    applymovement PLAYER m_BattleIsle_PlayerToArenaFromWest
    goto BattleFrontier_Isle_EnterBattlePositionAttendant

BattleFrontier_Isle_EnterBattlePositionFromNorth:
    applymovement PLAYER m_BattleIsle_PlayerToArenaFromNorth
    goto BattleFrontier_Isle_EnterBattlePositionAttendant

BattleFrontier_Isle_EnterBattlePositionFromSouth:
    applymovement PLAYER m_BattleIsle_PlayerToArenaFromSouth
    applymovement BATTLE_ISLE_ATTENDANT m_BattleIsle_AttendantToArena_WhenBelow
    waitmovement BATTLE_ISLE_ATTENDANT

BattleFrontier_Isle_EnterBattlePositionAttendant:
    applymovement BATTLE_ISLE_ATTENDANT m_BattleIsle_AttendantToArena
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight_2
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Isle_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_ISLE_ATTENDANT m_LookRight
    return

BattleFrontier_Isle_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_ISLE_OPPONENT
    applymovement BATTLE_ISLE_OPPONENT m_BattleIsle_OpponentToArena
    waitmovement ALLEVENTS
    return

BattleFrontier_Isle_PostBattleReset:
    applymovement PLAYER m_LookDown
    applymovement BATTLE_ISLE_ATTENDANT m_LookUp
    applymovement BATTLE_ISLE_OPPONENT m_BattleIsle_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_ISLE_OPPONENT
    return

BattleFrontier_Isle_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft_2
    waitmovement CAMERA
    special CAMERA_END
    @ The attendant leads on the way back - it is standing on the player's first step
    applymovement BATTLE_ISLE_ATTENDANT m_BattleIsle_AttendantToLobby
    applymovement PLAYER m_BattleIsle_PlayerToLobby
    waitmovement ALLEVENTS
    return

@ Movements
m_BattleIsle_PlayerToArenaFromNorth: .byte walk_left, walk_up, walk_up, walk_up, look_right, end_m
m_BattleIsle_PlayerToArenaFromWest: .byte walk_up, walk_up, walk_up, walk_up, look_right, end_m
m_BattleIsle_PlayerToArenaFromSouth: .byte walk_left, walk_up, walk_up, walk_up, walk_up, walk_up, look_right, end_m
m_BattleIsle_AttendantToArena_WhenBelow: .byte pause_long, pause_long, end_m
m_BattleIsle_AttendantToArena: .byte  walk_left, walk_up, walk_up, walk_up, look_right, end_m
m_BattleIsle_OpponentToArena: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, look_left, end_m
m_BattleIsle_OpponentLeaves: .byte walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleIsle_AttendantToLobby: .byte walk_down, walk_down, walk_down, walk_right, look_down, end_m
m_BattleIsle_PlayerToLobby: .byte walk_down, walk_down, walk_down, walk_down, walk_down, walk_right, look_up, end_m

@ ----------------------------------------------------------------------------
@ Battle Observatory Movements
@ ----------------------------------------------------------------------------

BattleFrontier_Observatory_EnterBattlePosition:
    msgbox gText_BattleFrontier_LeadToBattlePosition MSG_NORMAL
    applymovement PLAYER m_BattleObservatory_PlayerToBattlePosition
    applymovement BATTLE_OBSERVATORY_ATTENDANT m_BattleObservatory_AttendantToBattlePosition
    waitmovement ALLEVENTS
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveRight_2
    waitmovement CAMERA
    special CAMERA_END
    return

BattleFrontier_Observatory_PerBattleSetup:
    applymovement PLAYER m_LookRight
    applymovement BATTLE_OBSERVATORY_ATTENDANT m_LookRight
    return

BattleFrontier_Observatory_OpponentArrives:
    msgbox gText_BattleFrontier_CallingOpponent MSG_NORMAL
    showsprite BATTLE_OBSERVATORY_OPPONENT
    applymovement BATTLE_OBSERVATORY_OPPONENT m_BattleObservatory_OpponentToBattlePosition
    waitmovement ALLEVENTS
    return

@ The player's full entry of 3-4 Pokemon must be restored here, after 1-2 were chosen based on format
BattleFrontier_Observatory_PostBattleReset:
    callasm FrontierChallenge_RestoreObservatoryTeam
    applymovement PLAYER m_LookDown
    applymovement BATTLE_OBSERVATORY_ATTENDANT m_LookUp
    applymovement BATTLE_OBSERVATORY_OPPONENT m_BattleObservatory_OpponentLeaves
    call BattleFrontier_Common_CommentOnResult @ Before the wait, so it plays over the opponent leaving
    waitmovement ALLEVENTS
    closeonkeypress
    hidesprite BATTLE_OBSERVATORY_OPPONENT
    return

BattleFrontier_Observatory_LeaveBattlePosition:
    msgbox gText_BattleFrontier_LeadToLobby MSG_NORMAL
    special CAMERA_START
    applymovement CAMERA m_BattleFacility_CameraMoveLeft_2
    waitmovement CAMERA
    special CAMERA_END
    applymovement PLAYER m_BattleObservatory_PlayerToLobby
    applymovement BATTLE_OBSERVATORY_ATTENDANT m_BattleObservatory_AttendantToLobby
    waitmovement ALLEVENTS
    return

@ Both trainers reveal their teams, then send out 1 (singles) or 2 (doubles).
@ Both the player and oppponent can view the others' full options (species, moveset, items, etc.) to make an informed decision
BattleFrontier_Observatory_PreBattlePrompt:
    callasm FrontierChallenge_RevealObservatoryTeams
    callasm FrontierChallenge_NumObservatoryPicks
    compare LASTRESULT 0x2
    if equal _goto BattleFrontier_Observatory_RevealDoubles
    msgbox gText_BattleFrontier_ObservatoryReveal MSG_KEEPOPEN
    goto BattleFrontier_Observatory_OfferLook

@ Four revealed names instead of three, read out of the buffers in a different order
BattleFrontier_Observatory_RevealDoubles:
    msgbox gText_BattleFrontier_ObservatoryRevealDouble MSG_KEEPOPEN

@ Re-openable, so the player can look at as many of them as they like before deciding.
BattleFrontier_Observatory_OfferLook:
    msgbox gText_BattleFrontier_ObservatoryOfferLook MSG_YESNO
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Observatory_ChoosePicks
    callasm FrontierChallenge_BeginObservatoryView
    special SPECIAL_CHOOSE_PARTY_MON
    waitstate
    callasm FrontierChallenge_EndObservatoryView
    goto BattleFrontier_Observatory_OfferLook

BattleFrontier_Observatory_ChoosePicks:
    callasm FrontierChallenge_NumObservatoryPicks
    compare LASTRESULT 0x2
    if equal _goto BattleFrontier_Observatory_ChoosePicksDoubles
    msgbox gText_BattleFrontier_ObservatoryChoosePrompt MSG_KEEPOPEN
    goto BattleFrontier_Observatory_OpenPickScreen

BattleFrontier_Observatory_ChoosePicksDoubles:
    msgbox gText_BattleFrontier_ObservatoryChoosePromptDouble MSG_KEEPOPEN

@ Player picks 1 (singles) or 2 (doubles) pokemon to battle with
BattleFrontier_Observatory_OpenPickScreen:
    callasm FrontierChallenge_BeginObservatoryPick
    special SPECIAL_CHOOSE_FRONTIER_TEAM
    waitstate
    callasm FrontierChallenge_SendOutObservatoryPicks
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Observatory_ChoosePicks
    callasm FrontierChallenge_NumObservatoryPicks
    compare LASTRESULT 0x2
    if equal _goto BattleFrontier_Observatory_AnnounceDoubles
    msgbox gText_BattleFrontier_ObservatoryPlayerChoice MSG_KEEPOPEN
    callasm FrontierChallenge_ChooseObservatoryOpponentMons
    msgbox gText_BattleFrontier_ObservatoryOpponentChoice MSG_KEEPOPEN
    msgbox gText_BattleFrontier_ObservatoryBattleStarting MSG_NORMAL
    return

@ The opponent picks after the player, so it cannot be chosen around.
BattleFrontier_Observatory_AnnounceDoubles:
    msgbox gText_BattleFrontier_ObservatoryPlayerChoiceDouble MSG_KEEPOPEN
    callasm FrontierChallenge_ChooseObservatoryOpponentMons
    msgbox gText_BattleFrontier_ObservatoryOpponentChoiceDouble MSG_KEEPOPEN
    msgbox gText_BattleFrontier_ObservatoryBattleStarting MSG_NORMAL
    return

@ Movements
m_BattleObservatory_PlayerToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, walk_left, look_right, end_m
m_BattleObservatory_AttendantToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_left, pause_long, pause_long, walk_left, look_right, end_m
m_BattleObservatory_OpponentToBattlePosition: .byte walk_up, walk_up, walk_up, walk_up, walk_up, walk_up, walk_right, walk_right, look_left, end_m
m_BattleObservatory_OpponentLeaves: .byte walk_left, walk_left, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, end_m
m_BattleObservatory_PlayerToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, walk_down, look_up, end_m
m_BattleObservatory_AttendantToLobby: .byte walk_right, walk_right, walk_down, walk_down, walk_down, walk_down, walk_down, walk_left, look_right, pause_long, walk_right, walk_down, look_down, end_m

@ ============================================================================
@ Common Movements
@ ============================================================================

m_BattleFacility_CameraMoveRight_2: .byte walk_right, walk_right, end_m
m_BattleFacility_CameraMoveLeft_2: .byte walk_left, walk_left, end_m
m_BattleFacility_CameraMoveRight: .byte walk_right, walk_right, walk_right, end_m
m_BattleFacility_CameraMoveLeft: .byte walk_left, walk_left, walk_left, end_m

@ ============================================================================
@ Winning, and the Continue / Rest / Give up prompt
@ ============================================================================

BattleFrontier_Common_Win:
    setvar 0x8000 STREAK_INCREMENT
    special SPECIAL_UPDATE_FACILITY_STREAK
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_StoreChipsToGive
    compare LASTRESULT 0
    if equal _goto BattleFrontier_Common_WinNoRoomForChips
    msgbox gText_BattleFrontier_WinReward MSG_KEEPOPEN
    setvar 0x8000 ITEM_POKE_CHIP
    copyvar 0x8001 LASTRESULT
    callstd MSG_OBTAIN
    goto BattleFrontier_Common_AfterWin

@ Reminder: Player can only hold 999 PokeChips so they may get reduced (or no) rewards based on bag stock
BattleFrontier_Common_WinNoRoomForChips:
    msgbox gText_BattleFrontier_WinRewardCaseFull MSG_KEEPOPEN
    goto BattleFrontier_Common_AfterWin

@ After the reward and before the Continue / Rest / Give up menu, so players at the
@ Battle Factory can choose to adjust their team before saving it via resting
BattleFrontier_Common_AfterWin:
    call BattleFrontier_Common_PostWinSetup
    goto BattleFrontier_Common_ChallengeMenu

BattleFrontier_Common_PostWinSetup:
    switch VAR_BATTLE_FACILITY_NUM
    case IN_BATTLE_FACTORY, BattleFrontier_Factory_OfferSwap, _call
    return

@ Offer to continue, rest, or abandon (can't press B to choose)
@ This handles special text for Ace / Brain battles
BattleFrontier_Common_ChallengeMenu:
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_GetNextOpponentKind
    compare LASTRESULT FRONTIER_OPPONENT_ACE
    if equal _goto BattleFrontier_Common_ChallengeMenuAceNext
    compare LASTRESULT FRONTIER_OPPONENT_BRAIN
    if equal _goto BattleFrontier_Common_ChallengeMenuBrainNext
    msgbox gText_BattleFrontier_ChallengeMenuPrompt MSG_KEEPOPEN
    goto BattleFrontier_Common_ChallengeMenuOptions

BattleFrontier_Common_ChallengeMenuAceNext:
    msgbox gText_BattleFrontier_ChallengeMenuPromptAce MSG_KEEPOPEN
    goto BattleFrontier_Common_ChallengeMenuOptions

BattleFrontier_Common_ChallengeMenuBrainNext:
    msgbox gText_BattleFrontier_ChallengeMenuPromptBrain MSG_KEEPOPEN
    goto BattleFrontier_Common_ChallengeMenuOptions

BattleFrontier_Common_ChallengeMenuOptions:
    multichoiceoption gText_BattleFrontier_ChoiceContinue 0
    multichoiceoption gText_BattleFrontier_ChoiceRest 1
    multichoiceoption gText_BattleFrontier_ChoiceAbandon 2
    multichoice 0x0 0x0 THREE_MULTICHOICE_OPTIONS TRUE
    switch LASTRESULT
    case 0, BattleFrontier_Common_BattleLoop @ The entered team carries over
    case 1, BattleFrontier_Common_Rest
    case 2, BattleFrontier_Common_ConfirmAbandon
    goto BattleFrontier_Common_ChallengeMenu

@ ============================================================================
@ Runs left on hold
@ ============================================================================

@ Only hit when choosing a paused run. Player can still choose to cancel out without losing their streak
BattleFrontier_Common_RunOnHold:
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_IsProvidedTeamFacility
    compare LASTRESULT TRUE
    if equal _goto BattleFrontier_Common_RunOnHoldProvidedTeam
    msgbox gText_BattleFrontier_WelcomeBackRested MSG_KEEPOPEN
    goto BattleFrontier_Common_OnHoldMenu

@ The Maze and the Factory hand the player their team, so there is nothing to invite them to bring
BattleFrontier_Common_RunOnHoldProvidedTeam:
    msgbox gText_BattleFrontier_WelcomeBackRestedProvidedTeam MSG_KEEPOPEN
    goto BattleFrontier_Common_OnHoldMenu

@ Warned about the same way as the mid-run menu. The streak is whatever Rest left behind and the
@ facility vars naming the run are already loaded by BattleFrontier_Common_FormatChosen, so the
@ lookahead reads the held run rather than a stale one.
BattleFrontier_Common_OnHoldMenu:
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_GetNextOpponentKind
    compare LASTRESULT FRONTIER_OPPONENT_ACE
    if equal _goto BattleFrontier_Common_OnHoldMenuSpecialNext
    compare LASTRESULT FRONTIER_OPPONENT_BRAIN
    if equal _goto BattleFrontier_Common_OnHoldMenuBrainNext
    msgbox gText_BattleFrontier_OnHoldMenuPrompt MSG_KEEPOPEN
    goto BattleFrontier_Common_OnHoldMenuOptions

BattleFrontier_Common_OnHoldMenuSpecialNext:
    msgbox gText_BattleFrontier_OnHoldMenuPromptSpecial MSG_KEEPOPEN
    goto BattleFrontier_Common_OnHoldMenuOptions

BattleFrontier_Common_OnHoldMenuBrainNext:
    msgbox gText_BattleFrontier_OnHoldMenuPromptBrain MSG_KEEPOPEN
    goto BattleFrontier_Common_OnHoldMenuOptions

BattleFrontier_Common_OnHoldMenuOptions:
    multichoiceoption gText_BattleFrontier_ChoiceContinue 0
    multichoiceoption gText_BattleFrontier_ChoiceAbandon 1
    multichoiceoption gText_BattleFrontier_ChoiceKeepOnHold 2
    multichoice 0x0 0x0 THREE_MULTICHOICE_OPTIONS FALSE
    switch LASTRESULT
    case 0, BattleFrontier_Common_ResumeRun
    case 1, BattleFrontier_Common_ConfirmAbandonOnHold
    goto BattleFrontier_Common_LobbyMenu

@ Reminder: The player can leave and return with a different team, so we handle
@ party selection as though it were their first run
BattleFrontier_Common_ResumeRun:
    callasm FrontierChallenge_BufferFacilityInfo
    callasm FrontierChallenge_BufferNumMonsToEnter
    callasm FrontierChallenge_IsRentalFacility
    compare LASTRESULT TRUE
    if equal _goto BattleFrontier_Common_ResumeRentedRun
    call BattleFrontier_Common_EnterTeam
    compare LASTRESULT FALSE
    if equal _goto BattleFrontier_Common_OnHoldMenu
    goto BattleFrontier_Common_StartRun

@ A Battle Factory challenge is resumed with the team they had at the time of rest.
@ The player's real party still has to be backed up, or StartRun would overwrite it with the rentals.
BattleFrontier_Common_ResumeRentedRun:
    special SPECIAL_SAVE_PLAYER_PARTY
    goto BattleFrontier_Common_StartRun

@ When resting, the streak is saved and game modifiers are restored. The player
@ can choose to go to any other facility or just explore without losing their streak
BattleFrontier_Common_Rest:
    msgbox gText_BattleFrontier_ConfirmRest MSG_YESNO
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Common_ChallengeMenu
    callasm FrontierChallenge_StoreRentalTeam @ Before 0x28, while a rented team is still live in gPlayerParty
    special SPECIAL_LOAD_PLAYER_PARTY
    callasm FrontierChallenge_SetResting
    callasm FrontierChallenge_ClearFacilityVars @ Before the save, or the facility state would be on disk as well as in RAM.
    call BattleFrontier_Common_LeaveBattlePosition @ Also before the save, so the run is picked back up from the lobby.
    msgbox gText_BattleFrontier_Resting MSG_KEEPOPEN
    callasm FrontierChallenge_ForceSave
    waitstate
    goto BattleFrontier_Common_Exit

@ ============================================================================
@ Giving up and losing
@ ============================================================================

BattleFrontier_Common_ConfirmAbandon:
    call BattleFrontier_Common_AskAbandon
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Common_ChallengeMenu
    call BattleFrontier_Common_EndLiveRun
    call BattleFrontier_Common_LeaveBattlePosition
    goto BattleFrontier_Common_Abandoned

BattleFrontier_Common_ConfirmAbandonOnHold:
    call BattleFrontier_Common_AskAbandon
    compare LASTRESULT NO
    if equal _goto BattleFrontier_Common_OnHoldMenu
    call BattleFrontier_Common_EndRunOnHold
    goto BattleFrontier_Common_Abandoned

BattleFrontier_Common_AskAbandon:
    callasm FrontierChallenge_BufferFacilityInfo
    msgbox gText_BattleFrontier_ConfirmAbandon MSG_YESNO
    return

BattleFrontier_Common_Abandoned:
    msgbox gText_BattleFrontier_Abandoned MSG_KEEPOPEN
    goto BattleFrontier_Common_Exit

BattleFrontier_Common_Loss:
    call BattleFrontier_Common_EndLiveRun
    call BattleFrontier_Common_LeaveBattlePosition
    callasm FrontierChallenge_BufferFacilityInfo
    msgbox gText_BattleFrontier_Lost MSG_KEEPOPEN
    goto BattleFrontier_Common_Exit

@ Losing and giving up mid-run end in exactly the same state. The team the player entered
@ with is still live in gPlayerParty on this path, so their real party has to come back.
BattleFrontier_Common_EndLiveRun:
    setvar 0x8000 STREAK_RESET
    special SPECIAL_UPDATE_FACILITY_STREAK
    special SPECIAL_LOAD_PLAYER_PARTY
    callasm FrontierChallenge_End
    return

@ Giving up on a held run instead. No entered team is live, and the player's party must be
@ left alone - special 0x28 would overwrite it with SaveBlock1.playerParty, which tracks the
@ player's last save and by now can be well behind the team they're carrying.
BattleFrontier_Common_EndRunOnHold:
    setvar 0x8000 STREAK_RESET
    special SPECIAL_UPDATE_FACILITY_STREAK
    callasm FrontierChallenge_End
    return

.align 1
