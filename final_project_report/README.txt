프로젝트명 : Rainy scene rendering in OpenGL (5조)
학번 : 2023-26302
이름 : 안형서

# 구현

* main.cpp (Line 195 - 240)
	- rain streak, rain drop을 그리기 위한 버퍼, 배열 설정


* main.cpp (Line 510 - 585)
	- RainDrop 구조체
	- 화면에 맺히는 물방울 구현

* main.cpp (Line 510 - 633)
	- RainLine 구조체
	- 빗줄기 구현
	- 그외에 비와 관련된 주변 환경 parmeter 설정

* main.cpp (Line 987 - 1016)
	- RainLine 렌더링
	- 빗줄기 렌더링

* main.cpp (Line 1017 - 1085)
	- RainDrop 렌더링
	- 화면에 맺히는 물방울 raymarching 렌더링

* shader_rain.vs, shader_rain.fs 
	- 빗줄기 렌더링 셰이더

* shader_blobby.vs, shader_blobby.fs 
	- 화면에 맺히는 물방울 렌더링 셰이더
	- ray marching, phong Lighting 사용
	- ray marching 관련 코드는 아래 사이트 참조
		- https://iquilezles.org/articles/smin/
		- https://www.shadertoy.com/view/Xds3zN
		- http://www.iquilezles.org/www/articles/normalsSDF/normalsSDF.htm 
