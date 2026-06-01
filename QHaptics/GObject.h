#ifndef G_OBJECT_H
#define G_OBJECT_H

#include "QHaptics/QHUtilities.h"

enum G_OBJECT_TYPE {GENERIC, HAPTIC, COLLISION, ZONE, INTERACTIVE};
enum G_OBJECT_DISPLAY_TYPE {BASIC, SMOOTH, TEXTURED, MULTI_TEXTURED};
enum G_OBJECT_PROPERTY {IS_VISIBLE, IS_TOUCHABLE, IS_COLLIDABLE, IS_MOVEABLE, IS_USABLE};

class GObject{
protected:
	GLuint dList; 
	GLuint modelDList;
	GLMmodel* model;
	G_OBJECT_DISPLAY_TYPE dType;
	G_OBJECT_TYPE type; 
	GLuint texture_id;
	bool visibility;
	hduMatrix transform;
	double r,g,b,sFactor;
public:
	GObject();
	GObject(bool isStar);
	GObject(GObject obj, bool isStar);
	GObject(GObject obj, GLMmodel* amodel);
	GObject(GObject obj, GLuint basicDList);
	GObject(GLuint basicDList);
	GObject(GLMmodel* amodel);
	GObject(GLMmodel* amodel, GLuint atexture_id);
	GObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture);

	void setModel(GLMmodel* amodel);
	bool isUsingModel(GLMmodel* amodel);
	void setDisplayList(GLuint newList);
	hduMatrix getTransform();
	virtual void scale(double x, double y, double z);
	virtual void rotate(double angle, double x, double y, double z);
	virtual void translate(double x, double y, double z);
	void setScaleFactor(double scale);
	double getScaleFactor();
	bool isInitialized();
	void changeColor(double red,double green,double blue);
	void getColor(double colorRes[3]);
	void setTexture(GLuint atexture_id);
	virtual void drawGraphic(); //do scaling and rotation when drawing
	void changeDisplayType(G_OBJECT_DISPLAY_TYPE dtype); //updates 
	virtual void setTransform(hduMatrix atransform);
	G_OBJECT_TYPE getType();
	static void drawCube(float scaleX, float scaleY, float scaleZ);
	static void drawStartIndicator(float scaleX, float scaleY, float scaleZ);
	void constructBasicDList();
	void constructStarDList();
	bool isVisibile();
	void setVisibility(bool isVis);
	
protected:
	static void drawFace(int a, int b, int c, int d);
};

#endif