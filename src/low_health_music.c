#include "defines.h"
#include "defines_battle.h"
#include "../include/battle_interface.h"
#include "../include/m4a.h"
#include "../include/malloc.h"
#include "../include/sound.h"
#include "../include/constants/songs.h"

#include "../include/new/low_health_music.h"

/*
low_health_music.c
	Black/White-style low HP music. Vanilla's low HP handlers only play the FRLG beep (SE_LOW_HEALTH)
	over the battle theme. These replacements start the music patch's BW low HP track on the BGM
	player instead, replacing the battle theme outright, so end of battle fades, victory/caught
	music and cries all treat it like any other battle BGM.

	The BGM player can only hold one song, so the battle theme is paused by snapshotting the player
	and its tracks, and resumed by copying the snapshot back once no player-side Pokemon is in the red.

	When the low health music option is off, only the low health beep plays
*/

#define LOW_HP_MUSIC BGM_LOW_HEALTH

struct PausedBattleBGM
{
	struct MusicPlayerInfo info;
	struct MusicPlayerTrack tracks[MAX_MUSICPLAYER_TRACKS];
};

static bool8 IsLowHpMusicPlaying(void)
{
	return gMPlayInfo_BGM.songHeader == gSongTable[LOW_HP_MUSIC].header;
}

static bool8 AnyPlayerSideMonInRed(void)
{
	u8 bank = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);

	return gBattleSpritesDataPtr->bankData[bank].lowHpSong
		|| (IS_DOUBLE_BATTLE && gBattleSpritesDataPtr->bankData[PARTNER(bank)].lowHpSong);
}

static u32 GetBGMTrackCount(void)
{
	return min(gMPlayInfo_BGM.trackCount, MAX_MUSICPLAYER_TRACKS);
}

// m4aMPlayStop has already released every channel, so the copied tracks hold no channel links
// that the engine could later free twice.
static void SaveBattleBGM(struct PausedBattleBGM* paused)
{
	paused->info = gMPlayInfo_BGM;
	Memcpy(paused->tracks, gMPlayInfo_BGM.tracks, sizeof(struct MusicPlayerTrack) * GetBGMTrackCount());
}

static void RestoreBattleBGM(const struct PausedBattleBGM* paused)
{
	struct MusicPlayerInfo* bgm = &gMPlayInfo_BGM;

	m4aMPlayStop(bgm); // Releases the low HP music's channels before its tracks are overwritten

	// Same lock the engine takes, so a V-Blank m4aSoundMain can't run a half-copied player
	bgm->ident = ID_NUMBER + 1;

	bgm->songHeader = paused->info.songHeader;
	bgm->status = paused->info.status;
	bgm->priority = paused->info.priority;
	bgm->cmd = paused->info.cmd;
	bgm->clock = paused->info.clock;
	bgm->memAccArea = paused->info.memAccArea;
	bgm->tempoD = paused->info.tempoD;
	bgm->tempoU = paused->info.tempoU;
	bgm->tempoI = paused->info.tempoI;
	bgm->tempoC = paused->info.tempoC;
	bgm->fadeOI = paused->info.fadeOI;
	bgm->fadeOC = paused->info.fadeOC;
	bgm->fadeOV = paused->info.fadeOV;
	bgm->tone = paused->info.tone;
	Memcpy(bgm->tracks, paused->tracks, sizeof(struct MusicPlayerTrack) * GetBGMTrackCount());

	bgm->ident = ID_NUMBER;
	m4aMPlayContinue(bgm);
}

static void ClearLowHpMusicState(void)
{
	if (gNewBS->pausedBattleBGM != NULL)
		FREE_AND_SET_NULL(gNewBS->pausedBattleBGM);

	gNewBS->lowHpMusicReturnSong = NULL;
}

static void StartLowHpMusic(void)
{
	if (IsLowHpMusicPlaying()
	|| gBattleOutcome != 0 // Victory/caught music owns the BGM player from here on, but HP still gets re-checked
	|| gBattleStruct->wildVictorySong)
		return;

	ClearLowHpMusicState();
	m4aMPlayStop(&gMPlayInfo_BGM);

	gNewBS->pausedBattleBGM = Malloc(sizeof(struct PausedBattleBGM));
	if (gNewBS->pausedBattleBGM != NULL)
		SaveBattleBGM(gNewBS->pausedBattleBGM);
	else
		gNewBS->lowHpMusicReturnSong = gMPlayInfo_BGM.songHeader; // Out of heap: restart the theme instead

	MPlayStart(&gMPlayInfo_BGM, gSongTable[LOW_HP_MUSIC].header);
}

static void StopLowHpMusic(void)
{
	if (IsLowHpMusicPlaying())
	{
		if (gNewBS->lowHpMusicReturnSong != NULL)
			MPlayStart(&gMPlayInfo_BGM, gNewBS->lowHpMusicReturnSong);
		else if (gNewBS->pausedBattleBGM != NULL)
			RestoreBattleBGM(gNewBS->pausedBattleBGM);
		else
			PlayBGM(GetCurrentMapMusic()); // Battle themes are started through PlayNewMapMusic
	}

	ClearLowHpMusicState();
}

// Vanilla's beep: started by whichever player-side mon enters the red first, stopped once neither is
static void HandleLowHpBeep(u8 bank, bool8 inRed)
{
	struct BattleSpriteInfo* bankData = gBattleSpritesDataPtr->bankData;

	if (inRed)
	{
		if (!bankData[bank].lowHpSong)
		{
			if (!bankData[PARTNER(bank)].lowHpSong)
				PlaySE(SE_LOW_HEALTH);
			bankData[bank].lowHpSong = TRUE;
		}
	}
	else
	{
		bankData[bank].lowHpSong = FALSE;
		if (!IS_DOUBLE_BATTLE || !bankData[PARTNER(bank)].lowHpSong)
			m4aSongNumStop(SE_LOW_HEALTH);
	}
}

// Replaces vanilla HandleLowHpMusicChange, which every player-side controller calls after an HP bar
// finishes moving, after a switch-in, and on returning from the Bag/party menu.
void HandleLowHpMusicChange_BW(struct Pokemon* mon, u8 bank)
{
	u16 hp = GetMonData(mon, MON_DATA_HP, NULL);
	u16 maxHP = GetMonData(mon, MON_DATA_MAX_HP, NULL);
	bool8 inRed = GetHPBarLevel(hp, maxHP) == HP_BAR_RED;

	if (FlagGet(FLAG_OPTIONS_LOW_HEALTH_MUSIC_OFF))
	{
		HandleLowHpBeep(bank, inRed);
		return;
	}

	gBattleSpritesDataPtr->bankData[bank].lowHpSong = inRed;

	if (gNewBS == NULL)
		return;

	if (AnyPlayerSideMonInRed())
		StartLowHpMusic();
	else
		StopLowHpMusic();
}

// Replaces vanilla BattleStopLowHpSound. Every caller is ending the battle and either starts victory
// music right after or fades out, so the paused theme is deliberately not resumed here.
void BattleStopLowHpSound_BW(void)
{
	u8 bank = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);

	gBattleSpritesDataPtr->bankData[bank].lowHpSong = FALSE;
	if (IS_DOUBLE_BATTLE)
		gBattleSpritesDataPtr->bankData[PARTNER(bank)].lowHpSong = FALSE;

	m4aSongNumStop(SE_LOW_HEALTH);

	if (gNewBS != NULL)
		ClearLowHpMusicState();
}

// For mid-battle BGM changes: while the low HP music is up, the new song waits behind it instead
// and starts fresh once the low HP music ends, rather than the paused theme resuming.
// Re-requesting the song that is already playing or paused keeps its place instead of restarting it
// (a gym leader's last switch-in requests the last-mon theme from both switching.c and its slide).
void PlayBattleBGM(u16 songNum)
{
	const struct SongHeader* header = gSongTable[songNum].header;

	if (gNewBS != NULL && IsLowHpMusicPlaying())
	{
		if (gNewBS->pausedBattleBGM != NULL && gNewBS->pausedBattleBGM->info.songHeader == header)
			gNewBS->lowHpMusicReturnSong = NULL; // Resume the paused copy rather than restart it
		else
			gNewBS->lowHpMusicReturnSong = header;
	}
	else if (gMPlayInfo_BGM.songHeader != header
	|| !(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK)
	|| gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE)
		PlayBGM(songNum);
}

// Battles can end (running, whiteout, catching) while the theme is still paused
void FreeLowHpMusicState(void)
{
	if (gNewBS != NULL)
		ClearLowHpMusicState();
}
