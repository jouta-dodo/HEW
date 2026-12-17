#pragma once
#include "PuzzleConstants.h"

static constexpr int upperWidth = 5;
static constexpr int upperHeight = 3;
static constexpr int upperBlockState = 4;
static constexpr int upperFixing = 0;
static constexpr int upperMoving = 1;
static constexpr int upperSelecting = 2;
static constexpr int upperRecording = 3;
static constexpr int upperBlockSize = 50;

static constexpr int lowerWidth = 11;
static constexpr int lowerHeight = 7;
static constexpr float lowerSpace = 0.0f;
//static constexpr float lowerSpace = 5.0f;
static constexpr int lowerBlockState = 2;
static constexpr int lowerUnselected = 0;
static constexpr int lowerSelected = 1;
static constexpr float lowerBlockSize = (PuzzleConstants::TotalPuzzleWidth - (lowerWidth - 1) * lowerSpace) / lowerWidth;
static constexpr float TotalLowerHeight = lowerHeight * lowerBlockSize + (lowerHeight - 1) * lowerSpace;

static constexpr int blocklistWidth = 3;
static constexpr int blocklistHeight = 3;

static constexpr float DrawstartX = PuzzleConstants::PuzzleStartX;
static constexpr float DrawstartY = 420.0f;