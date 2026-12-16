// AI assistance: changes to existing parts, listed under "changes" in an AI import file.
#ifndef AUAIEDIT_H
#define AUAIEDIT_H

#include "auid.h"
#include "auscparts.h"
#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QStringList>

class AuScDesign;

namespace AuAiEdit
{
	struct AuAiChangeSet
	{
		AuScParts m_Changed;		// New versions of repainted and moved parts, by part id.
		QList<quint16> m_Deleted;
		QHash<QString, quint16> m_Refs;	// Existing parts the file names for new parts to use.
		QStringList m_Summary;		// One line per operation.
		QStringList m_Warnings;		// Things the changes may leave needing repair.
	};

	// Maps the faces of a new shape as the shape's "mapping" says (the same options as the "retexture" change, plus
	// "onlyTexture" to keep to the faces of one palette slot). Returns false and says why in 'error'.
	// After a cut: splits the four-cornered faces of 'after' that were not in 'before' and are not flat with an inward
	// corner, so they are drawn inside their outline. Returns how many it split.
	int SplitDamagedQuads(const AuScFaceList& before, AuScFaceList& after);

	bool MapShape(const QJsonObject& mapping, AuScFaceList& faces, QString& error);

	// Sets what a room void allows from "holdAccess" (inaccessible, armory, bar, feeder, fuelCoupling, vehicleBay, hold,
	// pantry, pharmacy or wardrobe: which hold the avatar reaches from inside the void) and "personnelAccess" (everyone, or a
	// list of command, crew, passengers and troops) in 'obj', whichever are there. Adds what it set to 'description'.
	bool ApplyVoidAccess(const QJsonObject& obj, AuScPart& part, QString& description, QString& error);

	// True if 'json' works with existing parts: it has "changes" or "refs".
	bool UsesExisting(const QByteArray& json);

	// Reads "changes" and "refs" against 'design', which is not altered. Parts sealed by an architect other than 'viewerId'
	// are refused. Returns false and describes the first problem in 'error'; 'edit' should then not be used.
	bool Read(const QByteArray& json, const AuScDesign& design, const AuId& viewerId, AuAiChangeSet& edit, QString& error);

	// Makes the changes on a private copy of a design, to see the result. The designer itself uses
	// AuAiDesigner::Apply, which can be undone.
	void Apply(const AuAiChangeSet& edit, AuScDesign& design);

	// Adds to "edit" the existing walls that new openings were cut into.
	void AddCuts(const AuScParts& altered, const AuScDesign& design, AuAiChangeSet& edit);
}

#endif
