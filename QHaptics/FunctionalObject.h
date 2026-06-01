#ifndef FUNCTIONAL_OBJECT_H
#define FUNCTIONAL_OBJECT_H

#include "QHaptics/InteractiveObject.h"

enum CONSTRAINT_TYPE {NONE, BALL, AXIAL, HINGE};//axial only permits rotation about the axis...hinge prevents movement as well.
enum OBJ_USABILITY {SIMPLE, POSITIONALLY, ORIENTATIONALLY, FULLY_USEABLE};

class FunctionalObject : public InteractiveObject{
protected:
	hduVector3Dd constraintPoint;
	hduVector3Dd constraintAxis;

	hduVector3Dd lockOnPoint;
	hduVector3Dd lockOnDirection;
	hduVector3Dd lockOnNormal;

	CONSTRAINT_TYPE constType;
	OBJ_USABILITY usability;
public:
	FunctionalObject();
	FunctionalObject(GLuint basicDList);
	FunctionalObject(GLMmodel* amodel);
	FunctionalObject(GLMmodel* amodel, GLuint atexture_id);
	FunctionalObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture);	

	void initializeInteractiveVars();
	void setUsability(OBJ_USABILITY use);
	void setConstraint(CONSTRAINT_TYPE cType);

	void setLockingPos(hduVector3Dd &pos, bool lockPos = false);
	void setLockingOrien(hduVector3Dd &direction, hduVector3Dd &norm, bool lockOrien = false);
	void setLocking(hduVector3Dd &pos, hduVector3Dd &direction, hduVector3Dd &norm, bool lockFull = false);

	void setConstraintPos(hduVector3Dd &pos, bool ballConst = false);
	void setConstraintAxis(hduVector3Dd &axis, bool axialConst = false);
	void setConstraintFull(hduVector3Dd &pos, hduVector3Dd &axis, bool hingeConst = false);

	virtual void grab();
	virtual void release();
	virtual void updateGraphicTransform();
};

#endif