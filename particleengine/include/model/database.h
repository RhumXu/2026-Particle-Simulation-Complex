#ifndef DATABASE_H
#define DATABASE_H

#include"particle.h"
#include"page.h"
#include<vector>
#include<string>
#include<utility>
#include<cstring>
#include<unordered_map>
#include<cstdint>
#include<cstddef>


struct particlelocation {
	std::size_t pageid;
	std::size_t recordposition;
};

class database {
private:
	std::vector<page>pages;
	std::unordered_map<std::uint64_t, particlelocation> particleindex;
	std::uint64_t makekey(int id, int frame) const;

public:
	bool addparticle(const particle& p);

	int getparticlecount() const;

	particle* findparticle(int id, int frame);

	bool updateparticle(int id, int frame, double mass, double charge, double x, double y, double z, double vx, double vy, double vz);

	bool deleteparticle(int id, int frame);

	bool validateparticle(const particle&p);

	bool savedatatofile(const std::string& filename)const;

	bool readdatafromfile(const std::string& filename);

	std::vector<particle> getparticlebyframe(int frame) const;
	
	std::vector<particle> getparticlehistory(int id) const;

	void addpage();

	int getpagecount() const;
};



#endif