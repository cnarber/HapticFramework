#ifndef QH_UTILITIES_H
#define QH_UTILITIES_H

/*********************************************************************
 * --- INCLUDES ---
 *********************************************************************/
#include <stdio.h>
#include <set>
//Must include glew before glut and OpenGL, must copy the glew32.dll into the executable dirtectory or place the dll in the system's path
//#include <GL/glew.h> 
//Above #include commented out as it is included as part of the modified GLM code (below #include)
#include "QHaptics/glm.h" //needed for obj model rendering, must copy the glm.dll into the executable dirtectory or place the dll in the system's path

#include <qgl.h>
#include <QtGui>

#include <math.h>
#include <assert.h>
#include <fstream>
#include <cstdlib> 
#include <windows.h>
#include <GL/glut.h>

//Included for collision detection
#include <SOLID.h>

// ALL Haptic Includes, so that no includes need to be done in extending class (only include QHapticWidget)

#include <HD/hd.h>
#include <HD/hdCompilerConfig.h>
#include <HD/hdDevice.h>
#include <HD/hdDefines.h>
#include <HD/hdExport.h>
#include <HD/hdScheduler.h>

#include <HL/hl.h>
#include <HL/hlCompilerConfig.h>
#include <HL/hlDefines.h>
#include <HL/hlExport.h>
#include <HL/hlTypes.h>

#include <HDU/hdu.h>

#include <HDU/hduError.h>
#include <HDU/hduGenericMatrix.h>
#include <HDU/hduHapticDevice.h>
#include <HDU/hduLine.h>
#include <HDU/hduLineSegment.h>
#include <HDU/hduMath.h>
#include <HDU/hduMatrix.h>
#include <HDU/hduPlane.h>
#include <HDU/hduQuaternion.h>
#include <HDU/hduRecord.h>
#include <HDU/hduVector.h>
#include <HDU/hduBoundBox.h>

#include <HLU/hlu.h>

////////////////////////////////////////////////////////////////////

#endif
