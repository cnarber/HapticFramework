#include "QHaptics/GObject.h"

GObject::GObject(){
	modelDList = -1;	
	model = 0;
	dType = G_OBJECT_DISPLAY_TYPE::BASIC;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = hduMatrix::createTranslation(0,0,0);
	constructBasicDList();
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

GObject::GObject(bool isStar){
	modelDList = -1;	
	model = 0;
	dType = G_OBJECT_DISPLAY_TYPE::BASIC;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = hduMatrix::createTranslation(0,0,0);
	if(isStar) this->constructStarDList();
	else constructBasicDList();
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

GObject::GObject(GObject obj, bool isStar){
	modelDList = -1;
	model = 0;
	dType = G_OBJECT_DISPLAY_TYPE::BASIC;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = obj.transform;
	if(isStar) this->constructStarDList();
	else constructBasicDList();
	visibility=obj.visibility;
	r=obj.r;g=obj.g;b=obj.b;
	sFactor = obj.sFactor;
}

GObject::GObject(GObject obj, GLuint basicDList){
	modelDList = -1;
	model = 0;
	dType = G_OBJECT_DISPLAY_TYPE::BASIC;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = obj.transform;
	dList = basicDList;
	visibility=obj.visibility;
	r=obj.r;g=obj.g;b=obj.b;
	sFactor = obj.sFactor;
}

GObject::GObject(GObject obj, GLMmodel* amodel){
	model = amodel;
	glmUnitize(model);
	modelDList = glmList(model, GLM_SMOOTH);
	dType = G_OBJECT_DISPLAY_TYPE::SMOOTH;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = obj.transform;
	constructBasicDList();
	visibility=obj.visibility;
	r=obj.r;g=obj.g;b=obj.b;
	sFactor = obj.sFactor;
}

GObject::GObject(GLuint basicDList){
	modelDList = -1;
	model = 0;
	dType = G_OBJECT_DISPLAY_TYPE::BASIC;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = hduMatrix::createTranslation(0,0,0);
	dList = basicDList;
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

GObject::GObject(GLMmodel* amodel){
	model = amodel;
	glmUnitize(model);
	modelDList = glmList(model, GLM_SMOOTH);
	dType = G_OBJECT_DISPLAY_TYPE::SMOOTH;
	type = G_OBJECT_TYPE::GENERIC; 
	texture_id = -1;
	transform = hduMatrix::createTranslation(0,0,0);
	constructBasicDList();
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

GObject::GObject(GLMmodel* amodel, GLuint atexture_id){
	model = amodel;
	glmUnitize(model);
	texture_id = atexture_id;
	modelDList = glmList(model, GLM_SMOOTH | GLM_TEXTURE);
	dType = G_OBJECT_DISPLAY_TYPE::TEXTURED;
	type = G_OBJECT_TYPE::GENERIC; 
	transform = hduMatrix::createTranslation(0,0,0);
	constructBasicDList();
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

GObject::GObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture){
	model = amodel;
	glmUnitize(model);
	texture_id = atexture_id;
	if(multi_texture){
		modelDList = glmList(model, GLM_SMOOTH | GLM_MULTI_TEXTURE);
		dType = G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED;
	} else {
		modelDList = glmList(model, GLM_SMOOTH | GLM_TEXTURE);
		dType = G_OBJECT_DISPLAY_TYPE::TEXTURED;
	}	
	type = G_OBJECT_TYPE::GENERIC; 	
	transform = hduMatrix::createTranslation(0,0,0);
	constructBasicDList();
	visibility=true;
	r=1;g=1;b=1;
	sFactor = 1;
}

bool GObject::isUsingModel(GLMmodel* amodel){return model==amodel;}
hduMatrix GObject::getTransform(){return transform;}
void GObject::setScaleFactor(double scale){sFactor=scale;}
double GObject::getScaleFactor(){return sFactor;}

void GObject::getColor(double colorRes[3]){
	colorRes[0]=r; colorRes[1]=g; colorRes[2]=b;
}

void GObject::setTexture(GLuint atexture_id){
	texture_id = atexture_id;
}
G_OBJECT_TYPE GObject::getType(){return type;}

void GObject::setModel(GLMmodel* amodel){
	model = amodel;
	glmUnitize(model);
	if(dType == G_OBJECT_DISPLAY_TYPE::TEXTURED && texture_id != -1) modelDList = glmList(model, GLM_SMOOTH | GLM_TEXTURE);
	else if(dType == G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED && texture_id != -1) modelDList = glmList(model, GLM_SMOOTH | GLM_MULTI_TEXTURE);
	else modelDList = glmList(model, GLM_SMOOTH);
}

void GObject::setDisplayList(GLuint newList){
	this->dList = newList;
}

void GObject::setTransform(hduMatrix atransform){
	transform = atransform;
}

bool GObject::isInitialized(){
	if(dList==0 && modelDList==-1) return false;
	return true;
}

void GObject::changeDisplayType(G_OBJECT_DISPLAY_TYPE dtype){
	if(dtype == G_OBJECT_DISPLAY_TYPE::BASIC) dType = dtype;
	if(dtype == G_OBJECT_DISPLAY_TYPE::SMOOTH && model != 0){
		modelDList = glmList(model, GLM_SMOOTH);
		dType = dtype;
	}
	if(dtype == G_OBJECT_DISPLAY_TYPE::TEXTURED && model != 0 && texture_id != -1){
		modelDList = glmList(model, GLM_SMOOTH | GLM_TEXTURE);
		dType = dtype;
	}
	if(dtype == G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED && model != 0 && texture_id != -1){
		modelDList = glmList(model, GLM_SMOOTH | GLM_MULTI_TEXTURE);
		dType = dtype;
	}
}

void GObject::constructBasicDList(){
	dList = glGenLists(1);
	glNewList(dList, GL_COMPILE);
		drawCube(1,1,1);
	glEndList(); 
}

void GObject::constructStarDList(){
	dList = glGenLists(1);
	glNewList(dList, GL_COMPILE);
		drawStartIndicator(1,1,1);
	glEndList(); 
}

void GObject::drawCube(float scaleX, float scaleY, float scaleZ){
	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
	glPushMatrix();

	glScalef(scaleX,scaleY,scaleZ);	
	
	drawFace(0,3,2,1);
	drawFace(2,3,7,6);
	drawFace(0,4,7,3);
	drawFace(1,2,6,5);
	drawFace(4,5,6,7);
	drawFace(0,1,5,4);

	glPopMatrix(); 
    glPopAttrib();
}

void GObject::drawFace(int a, int b, int c, int d){
	float vertices[8][3] ={
		{-0.5, -0.5, 0.5}, {-0.5, 0.5, 0.5}, {0.5, 0.5, 0.5},
		{0.5, -0.5, 0.5},{-0.5, -0.5, -0.5},{-0.5, 0.5, -0.5},
		{0.5, 0.5, -0.5},{0.5, -0.5, -0.5}};

	float normal[3] = {(vertices[a][0] + vertices[b][0] + vertices[c][0] + vertices[d][0])/4,
		(vertices[a][1] + vertices[b][1] + vertices[c][1] + vertices[d][1])/4,
		(vertices[a][2] + vertices[b][2] + vertices[c][2] + vertices[d][2])/4};

	glBegin(GL_QUADS);		
		glNormal3fv(normal);	
		glVertex3fv(vertices[a]);
		glVertex3fv(vertices[b]);	
		glVertex3fv(vertices[c]);	
		glVertex3fv(vertices[d]);		
	glEnd();
}

void GObject::changeColor(double red,double green,double blue){
	r=red;g=green;b=blue;
}

void GObject::drawGraphic(){
	if(!visibility)return;
	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
	glPushMatrix();
		glMultMatrixd(transform);
		glScaled(sFactor,sFactor,sFactor);
		if(dType == G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED){
			glActiveTextureARB(GL_TEXTURE1_ARB);
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, texture_id);
			glCallList(modelDList);
			glDisable(GL_TEXTURE_2D);
		}
		else if(dType == G_OBJECT_DISPLAY_TYPE::TEXTURED){
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, texture_id);
			glCallList(modelDList);
			glDisable(GL_TEXTURE_2D);
		} 
		else if(dType == G_OBJECT_DISPLAY_TYPE::SMOOTH){
			glColor3d(r,g,b);
			glCallList(modelDList);
		}
		else{
			glColor3d(r,g,b);
			glCallList(dList);
		}
	glPopMatrix();
	glPopAttrib();
}

void GObject::drawStartIndicator(float scaleX, float scaleY, float scaleZ){
	double adj = 0.75;
	double verts[10][2] ={
		{0.5*scaleX*adj,0}, {0.155*scaleX*adj, -0.476*scaleZ*adj}, {-0.405*scaleX*adj, -0.294*scaleZ*adj}, {-0.405*scaleX*adj, 0.294*scaleZ*adj}, {0.155*scaleX*adj, 0.476*scaleZ*adj},
		{0.081*scaleX,-0.059*scaleZ}, {0.081*scaleX,0.059*scaleZ}, {-0.031*scaleX,0.095*scaleZ}, {-.1*scaleX,0},{-0.031*scaleX,-0.095*scaleZ}};

	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
	glPushMatrix();
	glBegin(GL_TRIANGLES);		
		//top faces
		glNormal3f(0,1,0);
		glVertex3d(verts[0][0],0.05*scaleY,verts[0][1]);	
		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);	
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);

		glNormal3f(0,1,0);
		glVertex3d(verts[4][0],0.05*scaleY,verts[4][1]);	
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);	
		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);	

		glNormal3f(0,1,0);
		glVertex3d(verts[3][0],0.05*scaleY,verts[3][1]);	
		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);	
		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);

		glNormal3f(0,1,0);
		glVertex3d(verts[2][0],0.05*scaleY,verts[2][1]);	
		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);	
		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);	

		glNormal3f(0,1,0);
		glVertex3d(verts[1][0],0.05*scaleY,verts[1][1]);	
		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);	
		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);	

		//bottom faces
		glNormal3f(0,-1,0);
		glVertex3d(verts[0][0],-0.05*scaleY,verts[0][1]);	
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);

		glNormal3f(0,-1,0);
		glVertex3d(verts[4][0],-0.05*scaleY,verts[4][1]);		
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);	
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);

		glNormal3f(0,-1,0);
		glVertex3d(verts[3][0],-0.05*scaleY,verts[3][1]);		
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);

		glNormal3f(0,-1,0);
		glVertex3d(verts[2][0],-0.05*scaleY,verts[2][1]);		
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);	
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);

		glNormal3f(0,-1,0);
		glVertex3d(verts[1][0],-0.05*scaleY,verts[1][1]);		
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);	
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);
	glEnd();

	glBegin(GL_QUADS);		
		//Point Sides
		glVertex3d(verts[0][0],0.05*scaleY,verts[0][1]);		
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);	
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);
		glVertex3d(verts[0][0],-0.05*scaleY,verts[0][1]);

		glVertex3d(verts[0][0],0.05*scaleY,verts[0][1]);		
		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);	
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);
		glVertex3d(verts[0][0],-0.05*scaleY,verts[0][1]);

		glVertex3d(verts[1][0],0.05*scaleY,verts[1][1]);		
		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);	
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);
		glVertex3d(verts[1][0],-0.05*scaleY,verts[1][1]);

		glVertex3d(verts[1][0],0.05*scaleY,verts[1][1]);		
		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);	
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);
		glVertex3d(verts[1][0],-0.05*scaleY,verts[1][1]);

		glVertex3d(verts[2][0],0.05*scaleY,verts[2][1]);		
		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);	
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);
		glVertex3d(verts[2][0],-0.05*scaleY,verts[2][1]);

		glVertex3d(verts[2][0],0.05*scaleY,verts[2][1]);		
		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);	
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);
		glVertex3d(verts[2][0],-0.05*scaleY,verts[2][1]);

		glVertex3d(verts[3][0],0.05*scaleY,verts[3][1]);		
		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);	
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);
		glVertex3d(verts[3][0],-0.05*scaleY,verts[3][1]);

		glVertex3d(verts[3][0],0.05*scaleY,verts[3][1]);		
		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);	
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);
		glVertex3d(verts[3][0],-0.05*scaleY,verts[3][1]);

		glVertex3d(verts[4][0],0.05*scaleY,verts[4][1]);		
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);	
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);
		glVertex3d(verts[4][0],-0.05*scaleY,verts[4][1]);

		glVertex3d(verts[4][0],0.05*scaleY,verts[4][1]);		
		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);	
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);
		glVertex3d(verts[4][0],-0.05*scaleY,verts[4][1]);

		//Inner Planes
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);		
		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);	
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);

		glVertex3d(verts[5][0],0.05*scaleY,verts[5][1]);		
		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);	
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);
		glVertex3d(verts[5][0],-0.05*scaleY,verts[5][1]);

		glVertex3d(verts[9][0],0.05*scaleY,verts[9][1]);		
		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);	
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);
		glVertex3d(verts[9][0],-0.05*scaleY,verts[9][1]);

		glVertex3d(verts[8][0],0.05*scaleY,verts[8][1]);		
		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);	
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);
		glVertex3d(verts[8][0],-0.05*scaleY,verts[8][1]);

		glVertex3d(verts[7][0],0.05*scaleY,verts[7][1]);		
		glVertex3d(verts[6][0],0.05*scaleY,verts[6][1]);	
		glVertex3d(verts[6][0],-0.05*scaleY,verts[6][1]);
		glVertex3d(verts[7][0],-0.05*scaleY,verts[7][1]);
	glEnd();

	glPopMatrix(); 
    glPopAttrib();
}


void GObject::scale(double x, double y, double z){
	hduMatrix newMat = hduMatrix::createScale(x,y,z);
	this->transform=this->transform.multLeft(newMat);
}
void GObject::rotate(double angle, double x, double y, double z){
	hduMatrix newMat = hduMatrix::createRotation(x,y,z,angle/180.0*M_PI);
	this->transform=this->transform.multLeft(newMat);
}
void GObject::translate(double x, double y, double z){
	hduMatrix newMat = hduMatrix::createTranslation(x,y,z);
	this->transform=this->transform.multLeft(newMat);
}

bool GObject::isVisibile(){
	return visibility;
}
void GObject::setVisibility(bool isVis){
	visibility=isVis;
}