#ifndef ENGINE_PLAYER_H
#define ENGINE_PLAYER_H

#include "engine/entity.h"

// Per-player state, one per connected Link
typedef struct PL_WORK_ { // original name PL_WORK_
    /* 00 */ u8 prevMotion; // low byte of the last motionId; the animation restarts when it changes
    /* 01 */ u8 unk_01; // 0x80 | animationState while the player grips something
    /* 02 */ u8 jumpStatus; // 0 on the ground, 0x41 falling, 0x81 jumping off, bit 0x20 jump attack (kabutowari)
    /* 03 */ u8 shieldStatus; // nonzero while the shield is up, bit 7 in its first frame (shieldMove)
    /* 04 */ u8 attackStatus; // item use: one bit per item slot, the same bit << 4 in the first frame (PlSetSlotAttackBits, PlUpdateItems)
    /* 05 */ u8 heldObject; // how an object is held: 0 not, 1 gripping the map, 2 gripping an object, 3 lifting, 4 carrying
    /* 06 */ u8 pushTimer; // 0x80 = not pushing, 0xa0 / 0xa1 when a push starts; the low 7 bits count down to the end of the push
    /* 07 */ u8 bindFlags; // bit 7: held in place and not hurt this frame (BindPlayer, AddHeart); AfterPlayer clears it
    /* 08 */ u16 motionId; // animation/motion code set per Link action (walk 4, stand-up 0xc, item get 0xad, dead 0x1af)
    /* 0a */ u8 moveLock; // nonzero: the player does not walk; one bit per item slot (PlSetSlotMoveLock), the high bits last one frame:
                          // 0x10 PlStopMoveThisFrame, 0x80 on the boat and in hit_rupeelike (AfterPlayer keeps the low nibble)
    /* 0b */ u8 facingLock; // nonzero: the player does not turn to the input direction (JoyCdirSet is skipped)
    /* 0c */ u8 state;
    /* 0d */ u8 inputDirection; // direction (0-0x1f) of the held keys, 0xff = none
    /* 0e */ u8 animPriority; // the motion of a used item is only taken when the item has a higher priority
    /* 0f */ u8 magnetFlags; // magnetic glove: bit 0 in use, bit 1 polarity, bits 6-7 being pulled
    /* 10 */ u8 unk_10;
    /* 11 */ u8 floorTimer; // frames on the same floor cell
    /* 12 */ u8 floorType; // offset of the handler in the floor table; 0xff: none, 4: color panel
    /* 13 */ u8 prevFloorType; // floorType of the frame before
    /* 14 */ u8 floorIgnoreTimer; // counted down by AfterPlayer; while nonzero the floor has no effect
    /* 15 */ u8 unk_15;
    /* 16 */ u8 unk_16;
    /* 17 */ u8 unk_17;
    /* 18 */ u8 unk_18;
    /* 19 */ u8 unk_19;
    /* 1a */ u8 itemsBlocked; // nonzero: items cannot be used this frame (BindPlayer, wisp); the boat uses bit 7 for its rowers
    /* 1b */ u8 actionFlags; // bits 0x01, 0x08, 0x20, 0x40 and 0xc0 are tested by the sword and tame code
    /* 1c */ u8 heldItem; // id of the item the player holds (cockpit_move copies it to cockpitState.item / item2p)
    /* 1d */ u8 unk_1d;
    /* 1e */ u8 hitFlags; // bits 0x80 and 0x20 are tested by em2a, 0x60 by hit_jelly; also the equipment (boots) flags:
                          // boots stay while nonzero, 0x40 without 0x80 selects the active boots state (boots_init, boots_2)
    /* 1f */ u8 unk_1f;
    /* 20 */ u8 unk_20;
    /* 21 */ u8 tameState; // nonzero while tame is active; >= 0x14 selects the second tame table
    /* 22 */ u16 floorCell; // map cell under the feet * 2
    /* 24 */ u16 floorCellKind; // its cell kind; 0x176 + color is the player's own color panel
    /* 26 */ u8 swimState; // 0 = not swimming; set to 8 when falling into deep water, bit 7 while diving
    /* 27 */ u8 interactBlocked; // nonzero: the A button does not use objects this frame
    /* 28 */ Entity *entity;
    /* 2c */ Entity *weapon;
    /* 30 */ u8 interactDelay; // the same, counted down by AfterPlayer (0x2d after an item was taken and on a bind)
    /* 31 */ u8 unk_31;
    /* 32 */ u8 unk_32; // set by throw: the player was thrown onto the color panel of another player, floorTimer then starts at 10
    /* 33 */ u8 unk_33;
    /* 34 */ u8 speedFlags; // cleared every frame; bit 0 halves the speed, bit 1 doubles it
    /* 35 */ u8 pushDirection; // animationState when the push started; 0xff (bit 7) = not pushing
    /* 36 */ u16 statusFlags;
    /* 38 */ u8 stateTimer;
    /* 39 */ u8 stateParam; // goes to subtimer with a new state; in state 0xe the high byte of the motion (stateTimer is the low one)
    /* 3a */ u8 stateDuration; // goes to timer in state 0xe
    /* 3b */ u8 unk_3b;
    /* 3c */ u8 callState; // nonzero blocks the cockpit call animation
    /* 3d */ u8 unk_3d;
    /* 3e */ union {
        u8 unk_3e;
        struct {
            u8 power : 2;      // sword level (sword_move damage, radar power, kinomi)
            u8 defense : 2;    // taken off the damage of a hit (decVital, em2a_4, radar defense, kinomi, katti kind)
            u8 speed : 2;      // radar speed, kinomi
            u8 speedShift : 2; // shift of the partner's speed (singleplay_movepartner, singleplay_waitpartner)
        } nutBits; // two-bit counters cleared by ClearNut
    };
    /* 3f */ s8 yOffset;
    /* 40 */ u32 cellHistory[16]; // last 16 cells the player stood on, layer in bits 30-31; -1 = empty. Used to put the player
                                  // back after a fall
    /* 80 */ u8 unk_80[9];
    /* 89 */ u8 diveTimer; // frames until a diving player comes up
    /* 8a */ u8 unk_8a; // countdown timer (AfterPlayer decrements it)
    /* 8b */ struct {
        u8 pairRole : 2; // set to 1 / 3 for the two players of the single-player pair (and swapped with it); pot_puton tests 0
        u8 color : 2;    // color/palette index (PlWorkColorReset, iroyuka, crystal); cell kind 0x176 + color is the player's own
        u8 bind : 3;     // bind state (multiplay_main, BindPlayer); shifted left by the single-player update, tested by set11
        u8 partner : 1;  // marks the partner of the single-player mode (multiplay_main, frontcheck)
    } paletteBits;
    /* 8c */ s16 velX; // sliding speed on ice, at most +-0x180, slowed by 3 a frame
    /* 8e */ s16 velY;
    /* 90 */ Entity *holdObject; // object the player is attached to (the boat in set53_row)
} PlayerData; // size 0x94

extern PlayerData playerWork[4];
extern PlayerData *localPlayerWork; // current (local) player slot, set by multiplay_init
// One 8-byte record per player inside the game state (gameState.slots)
typedef struct GameSlot {
    /* 00 */ u32 flags;
    /* 04 */ union {
        u32 word4; // second save word, stored whole by setKnifeSaveData4S
        struct {
            u8 unk_04;
            u8 fieldBits; // bitfield written by ClearKeyUpdate
            u16 counter;
        };
    };
} GameSlot;

// One word of GameState.slotWords (per save slot)
typedef union GameSlotWord {
    u32 word;
    u8 stageProgress; // stage progress byte (setKnifeSaveData4S, ClearNewStageUpdate): bits 0-1 the next stage level in
                      // mode 5, bits 4-6 the stages cleared in mode 6; doorsel_init reads bits 0-1 and 2-3
} GameSlotWord;

// Game state block (gameState, 0xa0 bytes: MultiWorkInit clears it whole). Other symbols point inside it:
// data_0212c7f6 (+0x2e), data_0212c810 (+0x48),
// data_0212c81c (+0x54), data_0212c820 (+0x58), data_0212c824 (+0x5c), data_0212c828 (+0x60), data_0212c82c (+0x64),
// data_0212c830 (+0x68), data_0212c838 (+0x70), data_0212c84c (+0x84), data_0212c858 (+0x90).
typedef struct GameState {
    /* 00 */ u8 playerCount;
    /* 01 */ u8 stageNo;       // 0..3 rerolled by shuffleStage; also compared with 2 and 5 (mode) and indexes youseiFrameTable
    /* 02 */ u8 active;       // nonzero while the phase machine runs
    /* 03 */ u8 difficulty;   // indexes em2f_healthByDifficulty; get_maplevel uses difficulty + 3 in mode 2 (guess)
    /* 04 */ u8 phaseTimer;
    /* 05 */ u8 periodicFlag; // 0x81 when set by isBossFloor
    /* 06 */ u8 level;        // 1..3: indexes the per-level health and speed tables; heart level and rank use it
    /* 07 */ u8 gameMode;     // 6 selects the alternate threshold table
    /* 08 */ u32 score;
    /* 0c */ u32 rupees[4];   // per player, up to 99999 (item_rupee); the score is their sum. Also gameState_rupees
    /* 1c */ u32 frameCount;
    /* 20 */ u32 totalFrameCount;
    /* 24 */ u8 rupeeBonusFlags;
    /* 25 */ u8 rupeeTakeIndex;
    /* 26 */ u16 currentBgmId;
    /* 28 */ GameSlot slots[4];
    /* 48 */ u8 floorNo;
    /* 49 */ u8 unk_49;       // cleared by parts_init, never read
    /* 4a */ u8 unk_4a;
    /* 4b */ u8 partCursor;   // position in the shuffled part order (partOrder), 0..0x3f
    /* 4c */ u8 keyPartFlags;   // bit per part of the frame that still holds a key (space_key, takara_setWithFlag)
    /* 4d */ u8 heartLevel;   // set by CalcHeartLevel, picks the drop thresholds of setspawn
    /* 4e */ u8 usedPickMask; // bit per stageNo value already used
    /* 4f */ u8 phaseFlags;
    /* 50 */ u8 reviveCount;  // revivals so far (at most 10): index into the table of revival costs
    /* 51 */ u8 isPinch;      // the pinch music is playing
    /* 52 */ u8 battleBgmCount; // living enemies that keep the music 0x1a1 playing (provisional name)
    /* 53 */ u8 endingPlayer; // player shown in the ending (selectEndingLink)
    /* 54 */ u8 itemLevel[4];      // per player: set by itemlevel, row of the set01/setspawn/takara tables
    /* 58 */ u8 heldItems[4];      // per player: held item id, copied to PlayerData.heldItem by makemap_00
    /* 5c */ u8 keys[4];           // per player: AddKey adds one, usekey takes one
    /* 60 */ u8 health[4];         // per player: health in eighths of a heart (AddHeart, MPlayerSet)
    /* 64 */ u8 maxHearts[4];      // per player: heart containers (utsuwa); AddHeart caps health at 8 each
    /* 68 */ u8 kakeraCount[4];    // per player: kakera count (kakera_full, item_4, radar)
    /* 6c */ u8 radarStartIndex;
    /* 6d */ u8 radarFlags;
    /* 6e */ u8 clearState;
    /* 6f */ u8 warpPlayerMask;
    /* 70 */ Entity *radarChild[4]; // per type2: the rader child while it is shown, else NULL
    /* 80 */ s16 targetX; // target position of the heart marker (light_marker)
    /* 82 */ s16 targetY;
    /* 84 */ u8 startCells[8];     // (x, y) start cell per player, copied by MPlayerSet
    /* 8c */ u8 continueFlag;
    /* 8d */ u8 savedMapLevel;
    /* 8e */ u8 themeNo;       // game state byte
    /* 8f */ u8 unk_8f;
    /* 90 */ GameSlotWord slotWords[4]; // one word per save slot; MultiWorkInit keeps it across clears
} GameState;
extern GameState gameState;
extern u16 playerKeysPrev[4];

#endif
