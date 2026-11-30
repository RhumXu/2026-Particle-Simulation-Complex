#include<iostream>
#include<vector>
#include "../include/model/particle.h"
#include"../include/model/database.h"


using namespace std;



int main(){
	database db;

	particle p0{};//create a single text-purpose particle
	
	p0.id = 0;
	p0.frame = 0;

	p0.mass = 10.0;
	p0.charge = 9.0;

	p0.x = 0.0;
	p0.y = 10.0;
	p0.z = 0.0;

	p0.vx = 0.0;
	p0.vy = 10.0;
	p0.vz = 0.0;


	cout << "particleid:" << p0.id << '\n';

	if (!db.addparticle(p0)) {
		cout << "failed to add particle\n";
		return 1;
	}

	
	if (db.savedatatofile("particle.dat")) {
		std::cout << "databasesavedsuccessfully!\n";
	}
	else {
		std::cout << "databasesavedfailed\n";
	}

	


	return 0; 

}
















