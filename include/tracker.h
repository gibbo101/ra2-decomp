// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

class AbstractClass;
template<class T> class DynamicVectorClass;

void Detach_This_From_All(AbstractClass const * target, bool all = true);
void Process_Deferred_Deletion(void);

extern DynamicVectorClass<AbstractClass *> ObjectClassTracker;
extern DynamicVectorClass<AbstractClass *> AbstractTypeClassTracker;
extern DynamicVectorClass<AbstractClass *> TagClassTracker;
extern DynamicVectorClass<AbstractClass *> TriggerClassTracker;
extern DynamicVectorClass<AbstractClass *> AnimTracker;
extern DynamicVectorClass<AbstractClass *> FactoryClassTracker;
extern DynamicVectorClass<AbstractClass *> EventActionTracker;
extern DynamicVectorClass<AbstractClass *> WaypointPathClassTracker;
extern DynamicVectorClass<AbstractClass *> TeamClassTracker;
extern DynamicVectorClass<AbstractClass *> HouseTracker;
extern DynamicVectorClass<AbstractClass *> NeuronTracker;

extern DynamicVectorClass<AbstractClass *> ObjectsToDeleteList;
