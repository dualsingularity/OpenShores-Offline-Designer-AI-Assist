// AI assistance: the in-between steps of a door, for the "animateDoor" change.
#ifndef AUAIANIMATE_H
#define AUAIANIMATE_H

#include "auscparts.h"
#include <QString>

namespace AuAiAnimate
{
	// Gives the door 'part' 'steps' (1 to 9) shapes between its closed and open ones, found by swinging the closed
	// shape part of the way about the hinge that carries it onto the open one. Describes the swing in 'description'.
	// Returns false and says why in 'error', leaving 'part' unusable.
	bool Swing(AuScPart& part, int steps, QString& description, QString& error);
}

#endif
