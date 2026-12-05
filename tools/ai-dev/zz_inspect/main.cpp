#include "auaidesigner.h"
#include "auaiedit.h"
#include "auaidesigner.h"
#include "dadesigner.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFileInfo>
#include "aufilever.h"
#include "auaiimport.h"
#include <cstdio>
#include "auaiexport.h"
#include "auglobal.h"
#include "dgdata.h"
#include "auscdesign.h"
#include "auscparts.h"
#include "auscreport.h"
#include "auscface.h"
#include <QApplication>
#include <QFile>
#include <QMap>
#include <QStringList>
#include <QTextStream>
int main(int argc,char**argv){
	QApplication app(argc,argv);
	DgData* data=new DgData;
	gp_AuGlobal=new AuGlobal("OpenShores Mail","OpenShores","OpenShores",AuGlobal::MailClient,data);
	if(QString(argv[1])=="gdtest"){ int rc=data->LoadBasicGameData(); QTextStream(stdout)<<"rc="<<rc<<" commodities="<<gp_AuGlobal->m_CommodityArray.count()<<"\n"; if(rc||argc<3) return rc;
		QFile bf(argv[2]); if(!bf.open(QFile::ReadOnly)) return 2; AuScDesign* sd=dynamic_cast<AuScDesign*>(AuDesign::Unpack(bf.readAll())); if(!sd) return 3; sd->RefreshObstructionsCache(); AuScReport rr; sd->ReportDesign(rr); rr.ReportAnalysis(sd->State()); QStringList m; QTextStream(stdout)<<"analysis ran, ok="<<(int)rr.OkToManufacture(m,sd)<<" hull="<<sd->HullVolume()<<"\n"; return 0; }
	if(QString(argv[1])=="soh"){ data->LoadBasicGameData(); for(int a=2;a<argc;a++){ AuDesign* d=AuDesign::LoadFromFile(argv[a],SOH_FILE_TYPE); AuScDesign* sd=dynamic_cast<AuScDesign*>(d); printf("%s: %s\n",argv[a],sd?"ok":(d?"other design type":"load failed")); if(!sd) continue; QFile of(QString()+QFileInfo(argv[a]).completeBaseName()+".json"); of.open(QFile::WriteOnly); of.write(AuAiExport::ToJson(*sd,AuId(0))); if(getenv("ZZ_SOHUV")){ for(AuScParts::const_iterator i=sd->Parts().cbegin();i!=sd->Parts().cend();++i){ if((*i)->TypeName()!="Window") continue; AuScFaceList fl; (*i)->Faces(fl); int n=0; for(AuScFaceList::const_iterator f=fl.cbegin();f!=fl.cend()&&n<3;++f,++n){ printf("W %d %.2f %d",int((*f)->TextureIndex()),(*f)->Opacity(),int((*f)->IsPainted())); for(int v=0;v<(*f)->VertexCount();v++){ AuScPoint q=(*f)->Vertex(v); printf(" %.2f,%.2f,%.2f:%.3f,%.3f",q.x,q.y,q.z,q.TexCoord().x(),q.TexCoord().y()); } printf("\n"); } } } } return 0; }
	if(QString(argv[1])=="exp"){ data->LoadBasicGameData(); AuScDesign* sd=dynamic_cast<AuScDesign*>(AuDesign::LoadFromFile(argv[2],SOH_FILE_TYPE)); if(!sd) return 3; sd->RefreshObstructionsCache(); QFile of(argv[3]); of.open(QFile::WriteOnly); of.write(AuAiExport::ToJson(*sd,AuId(0))); return 0; }
	if(QString(argv[1])=="edit"){ data->LoadBasicGameData(); QFile bf(argv[2]); bf.open(QFile::ReadOnly); AuScParts in; QString err; QHash<QString,quint32> sys; QHash<int,AuDesignTex> pal; const bool soh=QString(argv[2]).endsWith(".SoH"); if(!soh && !AuAiImport::FromJson(bf.readAll(),in,err,&sys,&pal)) return 2;
		AuScDesign sd; AuScParts added; QHash<quint16,quint16> nu; for(AuScParts::const_iterator i=in.cbegin();i!=in.cend();++i) nu.insert(i.key(), sd.PartAdd(**i,added)); sd.FixPartAssociations(nu); sd.RefreshObstructionsCache(); AuAiImport::ApplySystems(sys,sd,err); sd.SetName("Test");
		AuDesign* loaded=soh?AuDesign::LoadFromFile(argv[2],SOH_FILE_TYPE):AuDesign::Unpack(sd.Pack()); AuId arch(0); { DaDesigner d0(0); d0.NewDesign(arch,"t",*loaded); const AuScDesign* c=dynamic_cast<const AuScDesign*>(d0.LockDesignForRead()); QFile o("base.export"); o.open(QFile::WriteOnly); o.write(AuAiExport::ToJson(*c,arch)); d0.UnlockDesign(); }
		for(int a=3;a<argc;a++){ QFile cf(argv[a]); cf.open(QFile::ReadOnly); QByteArray js=cf.readAll(); DaDesigner d(0); d.NewDesign(arch,"t",*loaded);
		 AuScDesign* copy; { const AuScDesign* c=dynamic_cast<const AuScDesign*>(d.LockDesignForRead()); copy=new AuScDesign(*c); d.UnlockDesign(); }
		 auto dump=[&](){ const AuScDesign* c=dynamic_cast<const AuScDesign*>(d.LockDesignForRead()); AuScDesign x(*c); d.UnlockDesign(); AuDesign* u=AuDesign::Unpack(x.Pack()); QByteArray j=AuAiExport::ToJson(*dynamic_cast<AuScDesign*>(u),arch); delete u; return j; };
		 QByteArray before=dump(); AuAiEdit::AuAiChangeSet e; QString er; printf("== %s\n",argv[a]);
		 if(!AuAiEdit::Read(js,*copy,arch,e,er)){ printf("  refused: %s\n",er.toUtf8().constData()); continue; }
		 AuAiEdit::Apply(e,*copy); AuScParts np, alt; if(!AuAiImport::FromJson(js,np,er,&sys,&pal,&copy->Parts(),&e.m_Refs,&alt)){ printf("  refused: %s\n",er.toUtf8().constData()); continue; } if(!alt.isEmpty()){ AuAiEdit::AuAiChangeSet cuts; cuts.m_Changed=alt; AuAiEdit::Apply(cuts,*copy); AuAiEdit::AddCuts(alt,*copy,e); }
		 foreach(const QString& l,e.m_Summary) printf("  %s\n",l.toUtf8().constData()); foreach(const QString& l,e.m_Warnings) printf("  WARN %s\n",l.toUtf8().constData());
		 AuScParts ad; QHash<quint16,quint16> n2; for(AuScParts::const_iterator i=np.cbegin();i!=np.cend();++i) n2.insert(i.key(),copy->PartAdd(**i,ad)); copy->FixPartAssociations(n2);
		 AuAiDesigner::Apply(d,arch,e.m_Changed,e.m_Deleted,np); QByteArray after=dump(); AuDesign* cu=AuDesign::Unpack(copy->Pack()); QByteArray pred=AuAiExport::ToJson(*dynamic_cast<AuScDesign*>(cu),arch);
		 { QFile o(QString(argv[a])+".after"); o.open(QFile::WriteOnly); o.write(after); QFile p(QString(argv[a])+".before"); p.open(QFile::WriteOnly); p.write(before); }
		 if(getenv("ZZ_SAVE")){ const AuScDesign* c=dynamic_cast<const AuScDesign*>(d.LockDesignForRead()); AuScDesign x(*c); d.UnlockDesign(); x.RefreshObstructionsCache(); printf("  saved=%d\n",int(x.SaveToFile(getenv("ZZ_SAVE"),SOH_FILE_TYPE))); }
		 d.Undo(arch); QByteArray undone=dump(); d.Redo(arch); QByteArray redone=dump(); { QFile o(QString(argv[a])+".redone"); o.open(QFile::WriteOnly); o.write(redone); AuDesign* u=AuDesign::Unpack(copy->Pack()); AuScDesign* us=dynamic_cast<AuScDesign*>(u); us->RefreshObstructionsCache(); AuScReport r; us->ReportDesign(r); QStringList m; r.OkToManufacture(m,us); printf("  refreshed hull=%u\n",us->HullVolume()); foreach(const QString& x,m) if(x.contains("Error")||x.contains("Warning")) printf("  MSG %s\n",x.toUtf8().constData()); } d.Undo(arch); QByteArray undone2=dump();
		 auto P=[](const QByteArray& j){ return QJsonDocument::fromJson(j).object().value("parts").toArray(); };
		 printf("  changed=%d predicted=%d undo=%d redo=%d undo2=%d parts %d->%d\n",int(before!=after),int(P(after)==P(pred)),int(P(undone)==P(before)),int(P(redone)==P(after)),int(P(undone2)==P(before)),P(before).size(),P(after).size()); }
		return 0; }
	if(QString(argv[1])=="aijson"){ QFile bf(argv[2]); if(!bf.open(QFile::ReadOnly)) return 2; AuScDesign* sd=dynamic_cast<AuScDesign*>(AuDesign::Unpack(bf.readAll())); if(!sd) return 3; QFile of(argv[3]); of.open(QFile::WriteOnly); of.write(AuAiExport::ToJson(*sd,AuId(0))); return 0; }
	if(QString(argv[1])=="mksoh"){ data->LoadBasicGameData(); QFile bf(argv[2]); bf.open(QFile::ReadOnly); AuScParts in; QString err; QHash<QString,quint32> sys; QHash<int,AuDesignTex> pal; if(!AuAiImport::FromJson(bf.readAll(),in,err,&sys,&pal)) return 2;
		AuScDesign sd; AuScParts added; QHash<quint16,quint16> nu; for(AuScParts::const_iterator i=in.cbegin();i!=in.cend();++i) nu.insert(i.key(), sd.PartAdd(**i,added)); sd.FixPartAssociations(nu); sd.RefreshObstructionsCache(); if(!AuAiImport::ApplySystems(sys,sd,err)) return 3; sd.SetName("Stage 2a Test");
		AuDesignTex tp[SCTEXI_Count]; sd.TexturePalette(tp); for(QHash<int,AuDesignTex>::const_iterator t=pal.cbegin();t!=pal.cend();++t) tp[t.key()]=t.value(); sd.SetTexturePalette(tp);
		printf("saved=%d\n",int(sd.SaveToFile(argv[3],SOH_FILE_TYPE))); return 0; }
	if(QString(argv[1])=="aiimport"){ data->LoadBasicGameData(); for(int a=2;a<argc;a++){ QFile bf(argv[a]); if(!bf.open(QFile::ReadOnly)) return 2; AuScParts in; QString err; QHash<QString,quint32> sys; QHash<int,AuDesignTex> pal; bool ok=AuAiImport::FromJson(bf.readAll(),in,err,&sys,&pal); printf("  palette=%d\n",int(pal.size())); printf("%s: ok=%d %s\n",argv[a],ok,err.toUtf8().constData()); if(!ok) continue;
		AuScDesign sd; AuScParts added; QHash<quint16,quint16> nu; for(AuScParts::const_iterator i=in.cbegin();i!=in.cend();++i){ nu.insert(i.key(), sd.PartAdd(**i,added)); AuScFaceList fl; (*i)->Faces(fl); int out=0; AuPoint c(0,0,5); foreach(AuScFace* fc,fl){ AuPoint n=fc->FaceNormal(); AuScPoint v=fc->Vertex(0); if(n.x*(v.x-c.x)+n.y*(v.y-c.y)+n.z*(v.z-c.z)>0) out++; } printf("  faces=%d outward=%d\n",fl.size(),out); }
		sd.FixPartAssociations(nu); sd.RefreshObstructionsCache(); { QString e2; bool a=AuAiImport::ApplySystems(sys,sd,e2); printf("  systems=%d %s hull=%u skel=%u\n",a,e2.toUtf8().constData(),sd.HullVolume(),sd.SkeletonVolume()); sd.SetName("Test"); } if(!pal.isEmpty()){ AuDesignTex tp[SCTEXI_Count]; sd.TexturePalette(tp); for(QHash<int,AuDesignTex>::const_iterator t=pal.cbegin();t!=pal.cend();++t) tp[t.key()]=t.value(); sd.SetTexturePalette(tp); } printf("  parts=%d hullVolume=%u\n",sd.Parts().count(),sd.HullVolume()); { AuScReport r; sd.ReportDesign(r); QStringList m; r.OkToManufacture(m,&sd); foreach(const QString& x,m) printf("  MSGS %s\n",x.toUtf8().constData()); for(AuScParts::const_iterator i=sd.Parts().cbegin();i!=sd.Parts().cend();++i) printf("  type %s\n",(*i)->TypeName().toUtf8().constData()); } /*GRAVDUMP*/ { QFile of(QString(argv[a])+".out"); of.open(QFile::WriteOnly); AuDesign* r2=AuDesign::Unpack(sd.Pack()); of.write(AuAiExport::ToJson(*dynamic_cast<AuScDesign*>(r2),AuId(0))); } if(getenv("ZZ_UV")){ AuDesign* u=AuDesign::Unpack(sd.Pack()); AuScDesign* us=dynamic_cast<AuScDesign*>(u); for(AuScParts::const_iterator i=us->Parts().cbegin();i!=us->Parts().cend();++i){ AuScFaceList fl; (*i)->Faces(fl); foreach(AuScFace* f,fl){ printf("UV %s %d %.2f",(*i)->TypeName().toUtf8().constData(),int(f->TextureIndex()),f->Opacity()); for(int v=0;v<f->VertexCount();v++){ AuScPoint q=f->Vertex(v); printf(" %.4f,%.4f,%.4f,%.5f,%.5f",q.x,q.y,q.z,q.TexCoord().x(),q.TexCoord().y());} printf("\n"); } } } if(getenv("ZZ_HELM")){ for(AuScParts::const_iterator i=sd.Parts().cbegin();i!=sd.Parts().cend();++i) if((*i)->IsHelm()){ AuPoint h=(*i)->OperatorLoc(); AuPoint start(h.x,h.y,h.z+3.0); AuPoint fn; bool well; AuDoorStateHash ds; AuLandingGearStateHash lg; AuLiftHash ls; double ht=sd.HeightAboveFloor(start,AuPoint(0,0,1),fn,well,ds,lg,ls); AuScFaceList fl; (*i)->Faces(fl); printf("HELM at %.2f,%.2f,%.2f start height %.2f feet above floor %.2f faces %d\n",h.x,h.y,h.z,ht,ht-3.0,fl.size()); for(AuScFaceList::const_iterator f=fl.cbegin();f!=fl.cend();++f){ AuPoint n=(*f)->FaceNormal(); printf("HF %d n %.1f,%.1f,%.1f",int((*f)->TextureIndex()),n.x,n.y,n.z); for(int v=0;v<(*f)->VertexCount();v++){AuScPoint q=(*f)->Vertex(v); printf(" %.2f,%.2f,%.2f:%.2f,%.2f",q.x,q.y,q.z,q.TexCoord().x(),q.TexCoord().y());} printf("\n");} } } { AuDesign* bk=AuDesign::Unpack(sd.Pack()); QByteArray j=AuAiExport::ToJson(*dynamic_cast<AuScDesign*>(bk),AuId(0)); QFile of("last_export.json"); of.open(QFile::WriteOnly); of.write(j); } QByteArray pk=sd.Pack(); AuDesign* rt=AuDesign::Unpack(pk); printf("  roundtrip parts=%d\n",rt?rt->Parts().count():-1); } return 0; }
	if(QString(argv[1])=="helmloc"){ data->LoadBasicGameData(); QFile bf(argv[2]); bf.open(QFile::ReadOnly); AuDesign* d=AuDesign::Unpack(bf.readAll()); AuPoint h=d->Parts().HelmLocation(); printf("helm operator %f %f %f\n",h.x,h.y,h.z); for(AuScParts::const_iterator i=d->Parts().cbegin();i!=d->Parts().cend();++i) if((*i)->IsHelm()){ AuPoint a,b; (*i)->ModelExtents(a,b); AuScFaceList fl; (*i)->Faces(fl); printf("screen %f %f %f - %f %f %f faces=%d\n",a.x,a.y,a.z,b.x,b.y,b.z,fl.size()); foreach(AuScFace* fc,fl){ AuPoint n=fc->FaceNormal(); printf(" n %f %f %f\n",n.x,n.y,n.z);} } return 0; }
	QFile f(argv[1]); if(!f.open(QFile::ReadOnly)) return 2;
	AuDesign* d=AuDesign::Unpack(f.readAll());
	AuScDesign* s=dynamic_cast<AuScDesign*>(d); if(!s) return 3;
	QTextStream o(stdout); o.setCodec("UTF-8");
	if(argc>2){ s->RefreshObstructionsCache(); }
	o<<"NAME\t"<<s->Name()<<"\nSTATE\t"<<s->State()<<"\n";
	o<<"VOL\thull="<<s->HullVolume()<<" armor="<<s->ArmorVolume()<<" bay="<<s->BayVolume()<<" cap="<<s->CapacitorVolume()<<" cryo="<<s->CryoBerthVolume()<<" ftl="<<s->FTLDriveVolume()<<" fuel="<<s->FuelVolume()<<" hold="<<s->HoldVolume()<<" life="<<s->LifeSupportVolume()<<" drive="<<s->ManeuverDriveVolume()<<" power="<<s->PowerPlantVolume()<<" sensor="<<s->SensorVolume()<<" shield="<<s->ShieldVolume()<<" frame="<<s->SkeletonVolume()<<"\n";
	const AuScParts& p=s->Parts();
	for(AuScParts::const_iterator i=p.cbegin();i!=p.cend();i++){
		const AuScPart* c=*i; AuScFaceList fl; c->Faces(fl);
		int verts=0; QMap<int,int> tex; int painted=0;
		AuPoint mn,mx; bool first=true;
		for(AuScFaceList::const_iterator k=fl.cbegin();k!=fl.cend();k++){verts+=(*k)->VertexCount();tex[(*k)->TextureIndex()]++; if((*k)->IsPainted())painted++;}
		bool ext=c->ModelExtents(mn,mx);
		QStringList t; for(QMap<int,int>::const_iterator q=tex.cbegin();q!=tex.cend();q++) t<<QString("%1:%2").arg(q.key()).arg(q.value());
		o<<"PART\t"<<i.key()<<"\t"<<(int)c->Type()<<"\t"<<c->PartName()<<"\t"<<c->GroupName()<<"\t"<<fl.size()<<"\t"<<verts<<"\t"<<painted<<"\t"<<t.join(",")<<"\t"<<c->AssociatedPartId()<<"\t"<<(int)c->AssociatedPartState()<<"\t"<<(int)c->IsOmitted()<<"\t";
		if(ext) o<<mn.x<<" "<<mn.y<<" "<<mn.z<<" "<<mx.x<<" "<<mx.y<<" "<<mx.z;
		o<<"\n";
	}
	o.flush();
	AuScReport r; s->ReportDesign(r); QStringList msgs; bool ok=r.OkToManufacture(msgs,s);
	o<<"OK\t"<<(int)ok<<"\n"; foreach(const QString& m,msgs) o<<"MSG\t"<<m<<"\n";
	o<<"CAPMAX\t"<<r.CapacitorMax()<<"\nLSNEED\t"<<r.LifeSupportNeeded()<<"\n";
	return 0;
}
