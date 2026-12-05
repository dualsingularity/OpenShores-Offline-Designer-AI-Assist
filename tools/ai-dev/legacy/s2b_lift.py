def sub(f,a,b,c=1):
    s=open(f).read(); assert a in s,(f,a); open(f,'w').write(s.replace(a,b,c))
f='auaiexport.cpp'
sub(f,'''			d["remoteVehicleDoor"] = door->IsRemoteVehicleDoor();
''','''			d["remoteVehicleDoor"] = door->IsRemoteVehicleDoor();
			if(door->IsTurboLiftDoor())
				d["stop"] = door->StopName();
''')
sub(f,'''		const AuScStatePart* stated = dynamic_cast<const AuScStatePart*>(&part);
		if(stated)
		{''','''		if(part.IsTurboLiftMesh())
		{
			// Where the car goes: each stop's offset from where the car was drawn.
			const AuScLift& lift = static_cast<const AuScLift&>(part);
			QJsonArray stops;
			foreach(const QString& name, lift.StopNames())
			{
				const AuPoint at = lift.StopMatrixAt(name).Translation();
				QJsonObject o;
				o["name"] = name;
				o["offset"] = QJsonArray() << at.x << at.y << at.z;
				stops.append(o);
			}
			out["stops"] = stops;
			out["atStop"] = lift.AtStop();
		}
		const AuScStatePart* stated = dynamic_cast<const AuScStatePart*>(&part);
		if(stated)
		{''')

f='auaiimport.cpp'
s=open(f).read()
a=s.index('		QList<quint16> links;\n		QString firstStop;')
loopstart=s.index('		for(int i=0; i<stops.size(); i++)',a)
loopend=s.index('		static_cast<AuScLift*>(parts.value(liftId))->SetStop(firstStop);')
funcstart=s.index('	// A car, the opening in its side, and the stops it travels between')
new_func='''	// Gives a lift one more stop: the car moved by the stop's "offset" from where it was drawn, a landing door cut where
	// the car's opening "lo".."hi" then comes, and that door's void and walk path.
	bool AddLiftStop(const QJsonObject& obj, const QJsonObject& stop, AuScParts& parts, const RoomRefs& rooms,
			quint16 liftId, const AuPoint& lo, const AuPoint& hi, quint16& pathId, QString& error)
	{
		const bool throughX = hi.x - lo.x < hi.y - lo.y;
		const double thickness = throughX ? hi.x - lo.x : hi.y - lo.y;
		const QString name = stop.value("name").toString();
		const quint16 landing = rooms.value(stop.value("landing").toString());
		AuPoint offset;
		if(name.isEmpty() || name.size() > 32 || !landing || !ReadPoint(stop.value("offset"), offset))
		{
			error = "needs each stop to have a \\"name\\", an \\"offset\\" from where the car was drawn and a \\"landing\\" room";
			return false;
		}
		AuScLift* lift = static_cast<AuScLift*>(parts.value(liftId));
		if(!lift->AddStop(name) || lift->StopNames().count(name) != 1)
		{
			error = "has two stops with the same name, or a name the designer rejects";
			return false;
		}
		lift->SetStop(name);
		AuMatrix4x4 move;
		move.Translate(offset);
		lift->TransformLiftStop(move);

'''
body=s[loopstart:loopend]
b=body.index('			const AuPoint at(lo + offset), to(hi + offset);')
e=body.index('			links.append(pathId);')
inner=body[b:e]
inner=inner.replace('			if(!HasLevel','			if(!ClearOfPresent(parts, at, to, error))\n				return false;\n			if(!HasLevel') if False else inner
inner=inner.replace('			AuPoint roomMin, roomMax;','			if(!ClearOfPresent(parts, at, to, error))\n				return false;\n			AuPoint roomMin, roomMax;')
inner=inner.replace('			const quint16 pathId = AddPart(path, obj, parts, error);\n','			pathId = AddPart(path, obj, parts, error);\n')
inner='\n'.join(l[1:] if l.startswith('\t') else l for l in inner.split('\n'))
new_func+=inner.rstrip()+'\n\t\treturn true;\n\t}\n\n'
new_loop='''		for(int i=0; i<stops.size(); i++)
		{
			const QJsonObject stop = stops[i].toObject();
			if(i == 0)
				firstStop = stop.value("name").toString();
			// AddStop takes a repeated name as a request to reset it.
			if(static_cast<AuScLift*>(parts.value(liftId))->StopNames().contains(stop.value("name").toString()))
			{
				error = "has two stops with the same name, or a name the designer rejects";
				return false;
			}
			quint16 pathId = 0;
			if(!AddLiftStop(obj, stop, parts, rooms, liftId, lo, hi, pathId, error))
				return false;
			links.append(pathId);
		}
'''
s=s[:loopstart]+new_loop+s[loopend:]
extra='''	// One more stop for a lift the design already has, named in "refs".
	bool ReadLiftStop(const QJsonObject& obj, AuScParts& parts, const RoomRefs& rooms, QString& error)
	{
		const quint16 liftId = liftRefs.value(obj.value("lift").toString());
		if(!liftId)
		{
			error = "needs \\"lift\\" to be a turbo lift named in \\"refs\\"";
			return false;
		}
		AuScLift* lift = static_cast<AuScLift*>(parts.value(liftId));
		const QString name = obj.value("name").toString();
		if(lift->StopNames().contains(name))
		{
			error = "names a stop the lift already has";
			return false;
		}
		const QString was = lift->AtStop();
		// The opening in the car, where the car was drawn, is kept in the lift's door jig.
		AuScPart* drawn = lift->Clone();
		static_cast<AuScLift*>(drawn)->SetStop(QString());
		static_cast<AuScLift*>(drawn)->SetState(AuScLift::DoorJig);
		AuScFaceList jig;
		drawn->Faces(jig);
		AuPoint lo, hi;
		if(!jig.isEmpty())
			jig.Extents(lo, hi);
		const bool usable = !jig.isEmpty();
		delete drawn;
		if(!usable)
		{
			error = "names a lift without a door jig, so where its door belongs is not known";
			return false;
		}
		lo.z -= DoorSill;
		quint16 pathId = 0;
		if(!AddLiftStop(obj, obj, parts, rooms, liftId, lo, hi, pathId, error))
			return false;
		if(!was.isEmpty())
			static_cast<AuScLift*>(parts.value(liftId))->SetStop(was);
		liftSeeds.insert(pathId);		// The lift itself leads there.
		return true;
	}

'''
s=s[:funcstart]+new_func+s[funcstart:]
k=s.index('	// The point at height "z" on the line from "a" to "b".')
s=s[:k]+extra+s[k:]
open(f,'w').write(s)
sub(f,'		if(type == "ladder")\n','		if(type == "liftStop")\n			return ReadLiftStop(obj, parts, rooms, error);\n		if(type == "ladder")\n')
sub(f,'	QSet<quint16> present;','	QSet<quint16> present;\n	QHash<QString, quint16> liftRefs;	// Existing turbo lifts named in "refs".\n	QSet<quint16> liftSeeds;			// Walk paths at new stops of those.')
sub(f,'	present.clear();\n	if(changing)','	present.clear();\n	liftRefs.clear();\n	liftSeeds.clear();\n	if(changing)')
sub(f,'				else if(part->IsDoor())\n					doorRefs','				else if(part->IsTurboLiftMesh())\n					liftRefs.insert(ri.key(), ri.value());\n				else if(part->IsDoor())\n					doorRefs')
sub(f,'berths, weapon "\n							"stations or doors.','berths, weapon "\n							"stations, doors or turbo lifts.')
sub(f,'			RetextureCuts(*before, **pi);','			if(!(*pi)->IsTurboLiftMesh())\n				RetextureCuts(*before, **pi);')
sub(f,'		while(!todo.isEmpty())\n		{\n			const quint16 current = todo.takeLast();\n			const AuScPathSeg seg','''		foreach(quint16 id, all)
			if(liftSeeds.contains(id) && !reached.contains(id))
			{
				todo.append(id);
				reached.insert(id);
			}
		while(!todo.isEmpty())
		{
			const quint16 current = todo.takeLast();
			const AuScPathSeg seg''')
sub(f,'light, contrail, walkPath, hatch, turboLift,','light, contrail, walkPath, hatch, turboLift, liftStop,')

f='auaiopening.h'
sub(f,'	// openings in flat walls are handled.','	// openings in flat walls are handled.') if False else None
sub(f,'QList<quint16>& walls,\n			QString& error);','QList<quint16>& walls,\n			QString& error, int holes = 2);')
sub(f,"replaced in 'changed' (new versions by part id, which may already hold some).","replaced in 'changed' (new versions by part id, which may already hold some). 'holes' is how many walls must be\n	// closed: 1 for a lift's landing door, as the car keeps its opening.")
f='auaiopening.cpp'
sub(f,'QList<quint16>& walls, QString& error)\n{','QList<quint16>& walls, QString& error, int holes)\n{')
sub(f,'if(to - from > Close ? filled < 2 : !filled && !closed)','if(to - from > Close ? filled < holes : !filled && !closed)')

f='auaiedit.cpp'
sub(f,'	QList<quint16> openings;\n','	QList<quint16> openings;\n	QSet<quint16> landings;				// Doors of removed lift stops.\n	QSet<quint16> lifts;\n')
sub(f,'op != "removeOpening" && op != "replace")','op != "removeOpening" && op != "replace"\n				&& op != "removeStop")')
sub(f,'delete, removeOpening or replace";','delete, removeOpening, replace or removeStop";')
sub(f,'''			if(op == "replace")''','''			if(op == "removeStop")
			{
				const QString stop = change.value("stop").toString();
				if(!part->IsTurboLiftMesh())
					why = "can only remove a stop from a turbo lift";
				else if(moved.contains(id))
					why = "moves a lift it also removes a stop from";
				else
				{
					const bool had = edit.changed.contains(id);
					AuScPart* copy = had ? edit.changed.value(id) : part->Clone();
					if(!copy->DeleteStop(stop))
						why = QString("names a \\"stop\\" the lift does not have; it has %1").arg(part->StopNames().join(", "));
					if(had)
						;
					else if(why.isEmpty())
						edit.changed.insert(id, copy);
					else
						delete copy;
				}
				if(why.isEmpty())
				{
					lifts.insert(id);
					edit.summary << QString("Remove stop \\"%1\\" from %2").arg(stop, Label(id, *part));
					int doors = 0;
					for(AuScParts::const_iterator pi = parts.cbegin(); pi != parts.cend(); ++pi)
						if((*pi)->IsTurboLiftDoor() && (*pi)->StopName() == stop
								&& parts.TurboLiftForDoor(pi.key(), *static_cast<const AuScDoor*>(*pi)) == id)
						{
							if((*pi)->IsLocked() || (*pi)->IsHidden())
								why = "removes a stop whose door is locked or hidden";
							else if((*pi)->IsSealed() && !(*pi)->ArchId().IsNull() && (*pi)->ArchId() != viewerId)
								why = "removes a stop whose door is sealed by another architect";
							openings.append(pi.key());
							landings.insert(pi.key());
							doors++;
						}
					if(!doors)
						edit.warnings << QString("No landing door was found for stop \\"%1\\"; check the walls there.").arg(stop);
				}
			}
			else if(op == "replace")''')
sub(f,'why = "names a turbolift door, whose opening cannot be filled yet";','why = "names a turbolift door; use removeStop on its lift";')
sub(f,'if(!AuAiOpening::Fill(id, parts, going, edit.changed, walls, why))','if(!AuAiOpening::Fill(id, parts, going, edit.changed, walls, why, landings.contains(id) ? 1 : 2))')
sub(f,'	// "refs": {"name": {"id": n, "expect": {...}}}','''	// A lift needs two stops to be any use, counting those the file adds.
	foreach(quint16 id, lifts)
	{
		int stops = edit.changed.value(id)->StopNames().size();
		foreach(const QJsonValue& v, root.value("parts").toArray())
		{
			const QJsonObject added = v.toObject();
			if(added.value("type").toString() == "liftStop" && quint16(root.value("refs").toObject()
					.value(added.value("lift").toString()).toObject().value("id").toInt()) == id)
				stops++;
		}
		if(stops < 2)
		{
			error = QString("%1 would be left with fewer than two stops. Add another, or delete the whole lift.")
					.arg(Label(id, *parts.value(id)));
			return false;
		}
		edit.warnings << "Check walk paths on the decks " + Label(id, *parts.value(id)) + " serves.";
	}
	// "refs": {"name": {"id": n, "expect": {...}}}''')
sub(f,'		edit.summary << "Cut an opening in " + Label(id, *design.Parts().value(id));','''		const AuScPart& part = *design.Parts().value(id);
		edit.summary << (part.IsTurboLiftMesh() ? "Add a stop to " : "Cut an opening in ") + Label(id, part);''')
