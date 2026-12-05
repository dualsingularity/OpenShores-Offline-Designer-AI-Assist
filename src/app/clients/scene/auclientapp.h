//-+---+---+---+---+---+---+---+---+---|---+---+---+---+---+---+-==+---+---+---|---+---+---+---+---+---+---+---+---+---+---+---+---|
// $Id: auclientapp.h,v 1.8 2022/02/19 18:39:05 daveh Exp $
// Copyright (c) 2022 Hazeron Freehold LLC
// All rights reserved.
//-+---+---+---+---+---+---+---+---+---|---+---+---+---+---+---+-==+---+---+---|---+---+---+---+---+---+---+---+---+---+---+---+---|

#ifndef AuClientApp_H
#define AuClientApp_H

#include "audesignerapp.h"

class AuClientApp : public AuDesignerApp
{
	Q_OBJECT;
public:	// Construction
	AuClientApp(int& argc, char** argv);
	virtual ~AuClientApp();

	virtual QString Icon128() const;

	virtual QString Icon32() const;

	virtual bool IsHazeronStarship() const
	{
		return false;
	}

	virtual QString Slogan() const;

	virtual QString DisplayName() const
	{
		return QString("Open Shipyard");
	}

	// The fork's own version. The OpenShores version numbers in AuUtil are unchanged, for compatibility.
	virtual QString VersionText() const
	{
		return QString("Version 1.0.0 beta, %1 (OpenShores %2%3%4)").arg(__DATE__)
				.arg(AuUtil::Version()).arg(AuUtil::LoginVersion()).arg(AuUtil::SceneVersion());
	}
};

#define auClientApp	((AuClientApp*)qApp)

#endif // AuClientApp_H
