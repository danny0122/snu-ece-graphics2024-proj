#ifndef RESOURCE_UTILS_H
#define RESOURCE_UTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include "opengl_utils.h"
using namespace std;
VAO* loadSplineControlPoints(string path)
{
	//TODO: load spline control point data and return VAO
	//You can make use of getVAOFromAttribData in opengl_utils.h
	
	ifstream file(path);

	if(!file.is_open())
	{
		cout << "Cannot open file " << path << endl; 
		return nullptr;
	}

	string line;
	int line_num = 1;
	vector<float> datas;
	vector<unsigned int> sizes;
	int size = 0;

	getline(file, line);
	istringstream iss(line);
	iss >> line_num;

	for(int i = 0; i < line_num; i++){

		getline(file, line);
		istringstream iss(line);
		float t;
		size = 0;
		while(iss >> t){
			datas.push_back(t);
			size++;
		}
	}
	sizes.push_back(size);

	file.close();

	return getVAOFromAttribData(datas, sizes);
	
}

VAO* loadBezierSurfaceControlPoints(string path)
{
	//(Optional)TODO: load surface control point data and return VAO.
	//You can make use of getVAOFromAttribData in opengl_utils.h
	return nullptr;
}
#endif