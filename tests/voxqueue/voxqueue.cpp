/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the speech queue on its own: the order lines come out in, what a
// duplicate does, the cap, the interrupt classes, and the standard slot.
// Needs no game data.

#include "voxqueue.h"

#include "doctest/doctest.h"

#include <string>

namespace {

std::string const Construction = "EVA_ConstructionComplete";
std::string const UnitReady = "EVA_UnitReady";
std::string const LowPower = "EVA_LowPower";
std::string const BaseUnderAttack = "EVA_BaseUnderAttack";
std::string const Accomplished = "EVA_MissionAccomplished";
std::string const IncomingTransmission = "EVA_IncomingTransmission";
std::string const Fail = "EVA_MissionFailed";

std::string Pop(VoxQueueClass & queue)
{
	std::string voice;
	queue.Next(voice);
	return(voice);
}

std::string Numbered(int index)
{
	return("Line" + std::to_string(index));
}

}


TEST_CASE("queued lines of equal priority play in order and do not cut")
{
	VoxQueueClass queue;
	CHECK_FALSE(queue.Submit(Construction, 50, VOXC_QUEUE, ""));
	queue.Submit(UnitReady, 50, VOXC_QUEUE, "");
	queue.Submit(LowPower, 50, VOXC_QUEUE, "");
	CHECK(queue.Count() == 3);
	CHECK(Pop(queue) == Construction);
	CHECK(Pop(queue) == UnitReady);
	CHECK(Pop(queue) == LowPower);
	CHECK(queue.Count() == 0);
	CHECK(Pop(queue).empty());
}


TEST_CASE("a higher priority line plays first, then the rest in order")
{
	VoxQueueClass queue;
	queue.Submit(Construction, 50, VOXC_QUEUE, "");
	queue.Submit(BaseUnderAttack, 100, VOXC_QUEUE, "");
	queue.Submit(UnitReady, 50, VOXC_QUEUE, "");
	CHECK(Pop(queue) == BaseUnderAttack);
	CHECK(Pop(queue) == Construction);
	CHECK(Pop(queue) == UnitReady);
}


TEST_CASE("a line already waiting or playing is not queued again, and no line is nothing")
{
	VoxQueueClass queue;
	queue.Submit(Construction, 50, VOXC_QUEUE, "");
	queue.Submit(Construction, 50, VOXC_QUEUE, "");
	CHECK_MESSAGE(queue.Count() == 1, "a waiting line is not queued twice");

	queue.Submit(UnitReady, 50, VOXC_QUEUE, UnitReady);
	CHECK_MESSAGE(queue.Count() == 1, "the playing line is not queued");
	CHECK_FALSE(queue.Contains(UnitReady));

	CHECK_FALSE(queue.Submit("", 50, VOXC_QUEUE, ""));
	CHECK(queue.Count() == 1);
}


TEST_CASE("a full queue drops its lowest priority line, or its oldest of equals, and plays a critical line first")
{
	VoxQueueClass queue;
	for (int i = 0; i < VoxQueueClass::MAX_PENDING; i++) {
		queue.Submit(Numbered(i), i == 3 ? 20 : 50, VOXC_QUEUE, "");
	}
	CHECK(queue.Count() == VoxQueueClass::MAX_PENDING);

	queue.Submit(BaseUnderAttack, 50, VOXC_QUEUE, "");
	CHECK_MESSAGE(queue.Count() == VoxQueueClass::MAX_PENDING, "the queue is still full");
	CHECK_MESSAGE(!queue.Contains(Numbered(3)), "the lowest priority line was dropped");
	CHECK(queue.Contains(BaseUnderAttack));

	queue.Submit(Accomplished, 255, VOXC_CRITICAL, "");
	CHECK(queue.Contains(Accomplished));
	CHECK_MESSAGE(!queue.Contains(Numbered(0)), "with equal priorities the oldest goes");
	CHECK(Pop(queue) == Accomplished);
}


TEST_CASE("a full queue of critical lines gives up its oldest")
{
	VoxQueueClass queue;
	for (int i = 0; i < VoxQueueClass::MAX_PENDING; i++) {
		queue.Submit(Numbered(i), 255, VOXC_CRITICAL, "");
	}
	queue.Submit(LowPower, 50, VOXC_QUEUE, "");
	CHECK(queue.Count() == VoxQueueClass::MAX_PENDING);
	CHECK(queue.Contains(LowPower));
	CHECK_FALSE(queue.Contains(Numbered(0)));
}


TEST_CASE("a line asked for now does not cut, but goes ahead of the queue")
{
	VoxQueueClass queue;
	queue.Submit(Construction, 50, VOXC_QUEUE, "");
	queue.Submit(UnitReady, 50, VOXC_QUEUE, "");
	CHECK_FALSE(queue.Submit(IncomingTransmission, 50, VOXC_QUEUED_INTERRUPT, LowPower));
	CHECK(Pop(queue) == IncomingTransmission);
	CHECK(Pop(queue) == Construction);
}


TEST_CASE("an interrupt cuts the playing line and empties the queue behind it")
{
	VoxQueueClass queue;
	queue.Submit(LowPower, 50, VOXC_QUEUE, "");
	CHECK(queue.Submit(Fail, 255, VOXC_INTERRUPT, Construction));
	CHECK(queue.Count() == 1);
	CHECK(Pop(queue) == Fail);
}


TEST_CASE("an interrupt with nothing playing cuts nothing")
{
	VoxQueueClass queue;
	CHECK_FALSE(queue.Submit(Fail, 255, VOXC_INTERRUPT, ""));
}


TEST_CASE("a critical line beats a line asked for now")
{
	VoxQueueClass queue;
	queue.Submit(Construction, 50, VOXC_QUEUED_INTERRUPT, "");
	queue.Submit(Accomplished, 255, VOXC_CRITICAL, "");
	CHECK(Pop(queue) == Accomplished);
	CHECK(Pop(queue) == Construction);
}


TEST_CASE("the standard slot holds one line, replaced only by a higher one, and plays after the queue")
{
	VoxQueueClass queue;
	CHECK_FALSE(queue.Submit(Construction, 50, VOXC_STANDARD, ""));
	queue.Submit(UnitReady, 50, VOXC_STANDARD, "");
	CHECK_MESSAGE(queue.Count() == 1, "an equal standard line is dropped");
	CHECK(queue.Contains(Construction));

	queue.Submit(BaseUnderAttack, 100, VOXC_STANDARD, "");
	CHECK(queue.Count() == 1);
	CHECK(queue.Contains(BaseUnderAttack));

	queue.Submit(LowPower, 50, VOXC_QUEUE, "");
	CHECK(Pop(queue) == LowPower);
	CHECK(Pop(queue) == BaseUnderAttack);
}
