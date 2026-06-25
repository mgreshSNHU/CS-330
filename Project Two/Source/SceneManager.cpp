///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ================
// This file contains the implementation of the `SceneManager` class, which is 
// responsible for managing the preparation and rendering of 3D scenes. It 
// handles textures, materials, lighting configurations, and object rendering.
//
// AUTHOR: Brian Battersby
// INSTITUTION: Southern New Hampshire University (SNHU)
// COURSE: CS-330 Computational Graphics and Visualization
//
// INITIAL VERSION: November 1, 2023
// LAST REVISED: December 1, 2024
//
// RESPONSIBILITIES:
// - Load, bind, and manage textures in OpenGL.
// - Define materials and lighting properties for 3D objects.
// - Manage transformations and shader configurations.
// - Render complex 3D scenes using basic meshes.
//
// NOTE: This implementation leverages external libraries like `stb_image` for 
// texture loading and GLM for matrix and vector operations.
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	// Load textures via relative paths from the project folder.
	bool bReturn = false;

	// Load object materials
	DefineObjectMaterials();

	// Load scene lighting
	SetupSceneLights();

	// Load basic meshes
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadPrismMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadSphereMesh();

	// Load texture images.
	CreateGLTexture("textures/cabin.jpg", "cabin");
	CreateGLTexture("textures/roof.jpg", "roof");
	CreateGLTexture("textures/porch.jpg", "porch");
	CreateGLTexture("textures/island.jpg", "island");
	CreateGLTexture("textures/dock.jpg", "dock");
	CreateGLTexture("textures/water.jpg", "water");

	// Bind loaded textures to OpenGL texture slots.
	BindGLTextures();

}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for defining the shader materials used
 *  in the scene
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	OBJECT_MATERIAL sandMaterial;
	sandMaterial.diffuseColor = glm::vec3(0.85f, 0.78f, 0.60f);
	sandMaterial.specularColor = glm::vec3(0.10f, 0.10f, 0.08f);
	sandMaterial.shininess = 4.0f;
	sandMaterial.tag = "sand";
	m_objectMaterials.push_back(sandMaterial);

	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.80f, 0.55f, 0.32f);
	woodMaterial.specularColor = glm::vec3(0.20f, 0.14f, 0.08f);
	woodMaterial.shininess = 12.0f;
	woodMaterial.tag = "wood";
	m_objectMaterials.push_back(woodMaterial);

	OBJECT_MATERIAL dockMaterial;
	dockMaterial.diffuseColor = glm::vec3(0.80f, 0.55f, 0.32f);
	dockMaterial.specularColor = glm::vec3(0.20f, 0.14f, 0.08f);
	dockMaterial.shininess = 12.0f;
	dockMaterial.tag = "dock";
	m_objectMaterials.push_back(dockMaterial);

	OBJECT_MATERIAL roofMaterial;
	roofMaterial.diffuseColor = glm::vec3(0.75f, 0.45f, 0.30f);
	roofMaterial.specularColor = glm::vec3(0.45f, 0.35f, 0.25f);
	roofMaterial.shininess = 28.0f;
	roofMaterial.tag = "roof";
	m_objectMaterials.push_back(roofMaterial);

	OBJECT_MATERIAL waterMaterial;
	waterMaterial.diffuseColor = glm::vec3(0.45f, 0.70f, 0.85f);
	waterMaterial.specularColor = glm::vec3(0.85f, 0.95f, 1.0f);
	waterMaterial.shininess = 64.0f;
	waterMaterial.tag = "water";
	m_objectMaterials.push_back(waterMaterial);

	OBJECT_MATERIAL glassMaterial;
	glassMaterial.diffuseColor = glm::vec3(0.70f, 0.90f, 1.0f);
	glassMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	glassMaterial.shininess = 48.0f;
	glassMaterial.tag = "glass";
	m_objectMaterials.push_back(glassMaterial);

	OBJECT_MATERIAL leafMaterial;
	leafMaterial.diffuseColor = glm::vec3(0.35f, 0.75f, 0.35f);
	leafMaterial.specularColor = glm::vec3(0.02f, 0.03f, 0.02f);
	leafMaterial.shininess = 2.0f;
	leafMaterial.tag = "leaf";
	m_objectMaterials.push_back(leafMaterial);

	OBJECT_MATERIAL barkMaterial;
	barkMaterial.diffuseColor = glm::vec3(0.45f, 0.28f, 0.15f);
	barkMaterial.specularColor = glm::vec3(0.06f, 0.04f, 0.03f);
	barkMaterial.shininess = 3.0f;
	barkMaterial.tag = "bark";
	m_objectMaterials.push_back(barkMaterial);

	OBJECT_MATERIAL rockMaterial;
	rockMaterial.diffuseColor = glm::vec3(0.50f, 0.50f, 0.48f);
	rockMaterial.specularColor = glm::vec3(0.20f, 0.20f, 0.18f);
	rockMaterial.shininess = 12.0f;
	rockMaterial.tag = "rock";
	m_objectMaterials.push_back(rockMaterial);

	OBJECT_MATERIAL wallMaterial;
	wallMaterial.diffuseColor = glm::vec3(0.95f, 0.82f, 0.58f);
	wallMaterial.specularColor = glm::vec3(0.20f, 0.18f, 0.12f);
	wallMaterial.shininess = 10.0f;
	wallMaterial.tag = "wall";
	m_objectMaterials.push_back(wallMaterial);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is used for defining the the lighting objects
 *  used in the scene
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Enable Phong lighting calculations in the fragment shader.
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// Warm sunlight positioned above and to the front-right of the island.
	m_pShaderManager->setVec3Value("pointLights[0].position", glm::vec3(6.0f, 8.0f, 5.0f));
	m_pShaderManager->setVec3Value("pointLights[0].ambient", glm::vec3(0.18f, 0.16f, 0.12f));
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", glm::vec3(1.0f, 0.88f, 0.62f));
	m_pShaderManager->setVec3Value("pointLights[0].specular", glm::vec3(1.0f, 0.95f, 0.80f));
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// Cool blue fill light from the opposite side to soften shadows.
	m_pShaderManager->setVec3Value("pointLights[1].position", glm::vec3(-6.0f, 4.0f, -5.0f));
	m_pShaderManager->setVec3Value("pointLights[1].ambient", glm::vec3(0.05f, 0.07f, 0.10f));
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", glm::vec3(0.18f, 0.25f, 0.40f));
	m_pShaderManager->setVec3Value("pointLights[1].specular", glm::vec3(0.20f, 0.25f, 0.35f));
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/***********************************************************
	* Water plane (large flat plane for the water)
	***********************************************************/
	scaleXYZ = glm::vec3(24.0f, 1.0f, 20.0f);
	positionXYZ = glm::vec3(0.0f, -0.66f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("water");
	SetShaderMaterial("water");
	m_basicMeshes->DrawPlaneMesh();

/*************************************************************
* Island base - rounded low-poly island
*
* The island is built from two large flattened boxes and four
* flattened cylinders at the corners. This creates a softer,
* rounded silhouette while still using simple primitive meshes.
**************************************************************/

	// Main rectangular island body 1
	scaleXYZ = glm::vec3(15.0f, 0.60f, 7.0f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, -0.35f, 1.0f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(6.0f, 6.0f);
	m_basicMeshes->DrawBoxMesh();

	// Main rectangular island body 2
	scaleXYZ = glm::vec3(12.0f, 0.60f, 10.0f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, -0.35f, 1.0f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(6.0f, 6.0f);
	m_basicMeshes->DrawBoxMesh();

	// Front-left rounded corner
	scaleXYZ = glm::vec3(1.5f, 0.60f, 1.5f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(-6.0f, -0.65f, -2.5f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Front-right rounded corner
	scaleXYZ = glm::vec3(1.5f, 0.60f, 1.5f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(6.0f, -0.65f, -2.5f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Back-left rounded corner
	scaleXYZ = glm::vec3(1.5f, 0.60f, 1.5f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(-6.0f, -0.65f, 4.5f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Back-right rounded corner
	scaleXYZ = glm::vec3(1.5f, 0.60f, 1.5f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(6.0f, -0.65f, 4.5f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("island");
	SetShaderMaterial("sand");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawCylinderMesh();

	/***********************************************************
	* Small Tree Trunk
	***********************************************************/
	scaleXYZ = glm::vec3(0.22f, 1.6f, 0.22f);
	positionXYZ = glm::vec3(6.2f, -0.05f, 4.6f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.45f, 0.28f, 0.15f, 1.0f);
	SetShaderMaterial("bark");
	m_basicMeshes->DrawCylinderMesh();

	/***********************************************************
	* Small Tree Foliage
	***********************************************************/
	scaleXYZ = glm::vec3(0.95f, 1.15f, 0.95f);
	positionXYZ = glm::vec3(6.2f, 1.35f, 4.6f);

	SetTransformations(scaleXYZ, 0.0f, 135.0f, 0.0f, positionXYZ);
	SetShaderColor(0.14f, 0.58f, 0.20f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Medium Tree Trunk
	***********************************************************/
	scaleXYZ = glm::vec3(0.28f, 2.1f, 0.28f);
	positionXYZ = glm::vec3(5.6f, 0.15f, -2.7f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.42f, 0.25f, 0.13f, 1.0f);
	SetShaderMaterial("bark");
	m_basicMeshes->DrawCylinderMesh();

	/***********************************************************
	* Medium Tree Foliage - lower layer
	***********************************************************/
	scaleXYZ = glm::vec3(1.15f, 1.15f, 1.15f);
	positionXYZ = glm::vec3(5.6f, 1.75f, -2.7f);

	SetTransformations(scaleXYZ, 0.0f, 90.0f, 0.0f, positionXYZ);
	SetShaderColor(0.10f, 0.48f, 0.15f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Medium Tree Foliage - upper layer
	***********************************************************/
	scaleXYZ = glm::vec3(0.85f, 1.0f, 0.85f);
	positionXYZ = glm::vec3(5.6f, 2.45f, -2.7f);

	SetTransformations(scaleXYZ, 0.0f, 45.0f, 0.0f, positionXYZ);
	SetShaderColor(0.15f, 0.60f, 0.22f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Large Tree Trunk
	***********************************************************/
	scaleXYZ = glm::vec3(0.35f, 3.0f, 0.35f);
	positionXYZ = glm::vec3(-5.0f, 0.0f, 4.5f);

	SetTransformations(scaleXYZ, 0.0f, 45.0f, 0.0f, positionXYZ);
	SetShaderColor(0.45f, 0.28f, 0.15f, 1.0f);
	SetShaderMaterial("bark");
	m_basicMeshes->DrawCylinderMesh();

	/***********************************************************
	* Large Tree Foliage - lower layer
	***********************************************************/
	scaleXYZ = glm::vec3(1.65f, 1.35f, 1.65f);
	positionXYZ = glm::vec3(-5.0f, 2.0f, 4.5f);

	SetTransformations(scaleXYZ, 0.0f, 25.0f, 0.0f, positionXYZ);
	SetShaderColor(0.10f, 0.48f, 0.15f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Large Tree Foliage - upper layer
	***********************************************************/
	scaleXYZ = glm::vec3(1.25f, 1.25f, 1.25f);
	positionXYZ = glm::vec3(-5.0f, 2.85f, 4.5f);

	SetTransformations(scaleXYZ, 0.0f, -20.0f, 0.0f, positionXYZ);
	SetShaderColor(0.14f, 0.58f, 0.20f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Large Tree Foliage - top layer
	***********************************************************/
	scaleXYZ = glm::vec3(0.85f, 0.95f, 0.85f);
	positionXYZ = glm::vec3(-5.0f, 3.55f, 4.5f);

	SetTransformations(scaleXYZ, 0.0f, 10.0f, 0.0f, positionXYZ);
	SetShaderColor(0.16f, 0.62f, 0.22f, 1.0f);
	SetShaderMaterial("leaf");
	m_basicMeshes->DrawConeMesh();

	/***********************************************************
	* Rock Cluster - large rock
	***********************************************************/
	scaleXYZ = glm::vec3(0.75f, 0.45f, 0.60f);
	positionXYZ = glm::vec3(3.2f, 0.05f, 3.8f);

	SetTransformations(scaleXYZ, 0.0f, 20.0f, 0.0f, positionXYZ);
	SetShaderColor(0.42f, 0.42f, 0.39f, 1.0f);
	SetShaderMaterial("rock");
	m_basicMeshes->DrawSphereMesh();

	/***********************************************************
	* Rock Cluster - medium rock
	***********************************************************/
	scaleXYZ = glm::vec3(0.55f, 0.35f, 0.50f);
	positionXYZ = glm::vec3(3.8f, 0.02f, 4.1f);

	SetTransformations(scaleXYZ, 0.0f, -25.0f, 0.0f, positionXYZ);
	SetShaderColor(0.50f, 0.50f, 0.47f, 1.0f);
	SetShaderMaterial("rock");
	m_basicMeshes->DrawSphereMesh();

	/***********************************************************
	* Rock Cluster - small rock
	***********************************************************/
	scaleXYZ = glm::vec3(0.38f, 0.25f, 0.35f);
	positionXYZ = glm::vec3(2.8f, -0.02f, 4.2f);

	SetTransformations(scaleXYZ, 0.0f, 45.0f, 0.0f, positionXYZ);
	SetShaderColor(0.36f, 0.36f, 0.34f, 1.0f);
	SetShaderMaterial("rock");
	m_basicMeshes->DrawSphereMesh();

	/***********************************************************
	* Dock platform
	***********************************************************/
	scaleXYZ = glm::vec3(4.4f, 0.16f, 1.6f);
	positionXYZ = glm::vec3(0.0f, -0.05f, 8.0f);

	SetTransformations(scaleXYZ, 0.0f, 90.0f, 0.0f, positionXYZ);
	SetShaderTexture("dock");
	SetShaderMaterial("dock");
	SetTextureUVScale(4.0f, 1.5f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	* Dock support posts
	***********************************************************/
	glm::vec3 dockPostPositions[] =
	{
		glm::vec3(-0.65f, -0.55f, 6.2f),
		glm::vec3(0.65f, -0.55f, 6.2f),
		glm::vec3(-0.65f, -0.55f, 8.0f),
		glm::vec3(0.65f, -0.55f, 8.0f),
		glm::vec3(-0.65f, -0.55f, 9.8f),
		glm::vec3(0.65f, -0.55f, 9.8f)
	};

	for (int i = 0; i < 6; i++)
	{
		scaleXYZ = glm::vec3(0.16f, 0.9f, 0.16f);
		positionXYZ = dockPostPositions[i];

		SetTransformations(scaleXYZ, 0.0f, 90.0f, 0.0f, positionXYZ);
		SetShaderColor(0.32f, 0.18f, 0.08f, 1.0f);
		SetShaderMaterial("wood");
		m_basicMeshes->DrawCylinderMesh();
	}

	/***********************************************************
	Cabin body (single tall box, first two stories)
	***********************************************************/
	scaleXYZ = glm::vec3(3.5f, 3.5f, 2.4f);
	positionXYZ = glm::vec3(0.0f, 1.75f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderTexture("cabin");
	SetShaderMaterial("wall");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	First and Second Story divider trim
	***********************************************************/
	scaleXYZ = glm::vec3(3.6f, 0.12f, 2.6f);
	positionXYZ = glm::vec3(0.0f, 2.06f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Second and Attic Story divider trim
	***********************************************************/
	scaleXYZ = glm::vec3(3.6f, 0.12f, 2.6f);
	positionXYZ = glm::vec3(0.0f, 3.5f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Gable / attic (triangular prism)
	***********************************************************/
	scaleXYZ = glm::vec3(3.5f, 2.5f, 1.9f);
	positionXYZ = glm::vec3(0.0f, 4.5f, 0.0f);
	SetTransformations(scaleXYZ, -90.0f, 180.0f, 0.0f, positionXYZ);
	SetShaderTexture("cabin");
	SetShaderMaterial("wall");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawPrismMesh();

	/***********************************************************
	Roof left slope
	***********************************************************/
	scaleXYZ = glm::vec3(2.9f, 0.15f, 2.9f);
	positionXYZ = glm::vec3(-1.0f, 4.5f, 0.0f);
	SetTransformations(scaleXYZ, 0.0f, 90.0f, 45.0f, positionXYZ);
	SetShaderTexture("roof");
	SetShaderMaterial("roof");
	SetTextureUVScale(3.0f, 3.0f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Roof right slope
	***********************************************************/
	scaleXYZ = glm::vec3(2.9f, 0.15f, 2.9f);
	positionXYZ = glm::vec3(1.0f, 4.5f, 0.0f);
	SetTransformations(scaleXYZ, 0.0f, 90.0f, -45.0f, positionXYZ);
	SetShaderTexture("roof");
	SetShaderMaterial("roof");
	SetTextureUVScale(3.0f, 3.0f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Front door
	***********************************************************/
	scaleXYZ = glm::vec3(0.7f, 1.3f, 0.08f);
	positionXYZ = glm::vec3(0.0f, 0.75f, 1.21f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.545f, 0.000f, 0.000f, 1.0f); // Dark Red
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Lower story left window
	***********************************************************/
	scaleXYZ = glm::vec3(0.6f, 0.55f, 0.08f);
	positionXYZ = glm::vec3(-1.1f, 1.1f, 1.21f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.678f, 0.847f, 0.902f, 1.0f); // Light Blue
	SetShaderMaterial("glass");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Lower story right window
	***********************************************************/
	scaleXYZ = glm::vec3(0.6f, 0.55f, 0.08f);
	positionXYZ = glm::vec3(1.1f, 1.1f, 1.21f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.678f, 0.847f, 0.902f, 1.0f); // Light Blue
	SetShaderMaterial("glass");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Upper story front window (center, above door)
	***********************************************************/
	scaleXYZ = glm::vec3(0.7f, 0.6f, 0.08f);
	positionXYZ = glm::vec3(0.0f, 2.9f, 1.21f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.678f, 0.847f, 0.902f, 1.0f); // Light Blue
	SetShaderMaterial("glass");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Porch deck
	***********************************************************/
	scaleXYZ = glm::vec3(3.2f, 0.18f, 1.4f);
	positionXYZ = glm::vec3(0.0f, 0.09f, 2.11f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderTexture("porch");
	SetShaderMaterial("wood");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Porch steps
	***********************************************************/
	// Step 1 (top)
	scaleXYZ = glm::vec3(1.4f, 0.12f, 0.35f);
	positionXYZ = glm::vec3(0.0f, 0.06f, 2.83f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderTexture("porch");
	SetShaderMaterial("wood");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawBoxMesh();

	// Step 2 (bottom)
	scaleXYZ = glm::vec3(1.6f, 0.06f, 0.35f);
	positionXYZ = glm::vec3(0.0f, 0.03f, 3.18f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderTexture("porch");
	SetShaderMaterial("wood");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Porch posts (four square posts)
	***********************************************************/
	// Front left post
	scaleXYZ = glm::vec3(0.14f, 1.2f, 0.14f);
	positionXYZ = glm::vec3(-1.45f, 0.69f, 2.72f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Front right post
	scaleXYZ = glm::vec3(0.14f, 1.2f, 0.14f);
	positionXYZ = glm::vec3(1.45f, 0.69f, 2.72f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Back left post (at cabin face)
	scaleXYZ = glm::vec3(0.14f, 1.2f, 0.14f);
	positionXYZ = glm::vec3(-1.45f, 0.69f, 1.52f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Back right post (at cabin face)
	scaleXYZ = glm::vec3(0.14f, 1.2f, 0.14f);
	positionXYZ = glm::vec3(1.45f, 0.69f, 1.52f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Pergola beams (running front-to-back)
	***********************************************************/
	// Left side beam
	scaleXYZ = glm::vec3(0.12f, 0.12f, 1.34f);
	positionXYZ = glm::vec3(-1.45f, 1.35f, 2.12f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Right side beam
	scaleXYZ = glm::vec3(0.12f, 0.12f, 1.34f);
	positionXYZ = glm::vec3(1.45f, 1.35f, 2.12f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	/***********************************************************
	Pergola cross beams (running left-to-right)
	***********************************************************/
	// Front cross beam
	scaleXYZ = glm::vec3(3.02f, 0.10f, 0.12f);
	positionXYZ = glm::vec3(0.0f, 1.41f, 2.72f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Middle cross beam
	scaleXYZ = glm::vec3(3.02f, 0.10f, 0.12f);
	positionXYZ = glm::vec3(0.0f, 1.41f, 2.12f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();

	// Back cross beam
	scaleXYZ = glm::vec3(3.02f, 0.10f, 0.12f);
	positionXYZ = glm::vec3(0.0f, 1.41f, 1.52f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderColor(0.824f, 0.412f, 0.118f, 1.0f); // Chocolate
	SetShaderMaterial("wood");
	m_basicMeshes->DrawBoxMesh();
}