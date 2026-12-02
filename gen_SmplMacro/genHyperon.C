#include "TROOT.h"
#include "TLorentzVector.h"
#include "TF1.h"
#include "TMath.h"
#include "TRandom.h"
#include "TString.h"
#include <string>


Double_t Gamma(Double_t *x, Double_t *par){
	Double_t Q2 = x[0];
	Double_t W2 = par[0];
	Double_t beamE = par[1];
	Double_t W2_max = par[2]*par[2];
	Double_t proton_mass = 0.938; //To-Do: move to header
	Double_t recoilE = (W2_max - Q2 - W2)/(2*proton_mass);
	Double_t theta_e = 2*std::asin(std::sqrt(Q2/(4*beamE*recoilE)));
	
	
	Double_t epsilon = 1.0/(1.0 + 2*std::tan(theta_e/2.0)*std::tan(theta_e/2.0)*(recoilE*recoilE + beamE*beamE - 2*beamE*recoilE*std::cos(theta_e))/Q2);
	
	Double_t gamma = (1.0/137.0)/(2*std::pow(3.14159,2))*(recoilE/beamE)*((W2 - proton_mass*proton_mass)/(2*proton_mass))*(1.0/Q2)*(1.0/(1-epsilon));
	
	return gamma;
}

Double_t lambdaDecayLength(Double_t lambda_p){
	Double_t lambda_mass = 1.116; //GeV
	Double_t lambda_mlt = 2.62e-10; //seconds
	Double_t lambda_mdl = (lambda_p/lambda_mass)*lambda_mlt*TMath::C()*10e3; //in mm
	TF1 *fdecayLength = new TF1("fdecayLength", "[0]*exp(-1.0/[0]*x)", 0, 10*lambda_mdl);
	fdecayLength->SetParameter(0,lambda_mdl);
	
	return fdecayLength->GetRandom();
}

Double_t GetBeamEnergy(){
	//To-Do: update with energy distribution
	return 11.0;
}

/*Double_t genThetaP(Double_t beamPol){
	//To-Do: update with weak decay slope
	TRandom3 r;
	return TMath::Pi()*r.Rndm();
}*/

Double_t genThetaK(Double_t W2, TString HypName){
	//TRandom3 r;
	//return TMath::Pi()*r.Rndm();
	
	Double_t proton_mass = 0.938; //To-Do: move to header
	Double_t Egamma = (W2 - std::pow(proton_mass,2))/(2*proton_mass);
	if(Egamma > 2.8){Egamma = 2.8;} //no data coverage above this so this assumes the cosTheta_K distribution remains relatively unchanged at high W
	
	
	Double_t par[5];
	
	if(HypName == "lambda"){
		if(Egamma < 1.135){
			par[0] = 0.56;
			par[1] = -1.8 + 2.1*Egamma;
			par[2] = 0;
			par[3] = 0;
			par[4] = 0;
		}
		else{
			par[0] = ((Egamma < 1.435)?1:0)*0.5315 + ((Egamma >= 1.435)?1:0)*(exp(2.433 - 2.243*Egamma));
			par[1] = ((Egamma < 1.9)?1:0)*(-0.7623 + 1.66*Egamma - 0.4914*std::pow(Egamma,2)) + ((Egamma >=1.9)?1:0)*(exp(7.054-3.948*Egamma));
			par[2] = ((Egamma < 2.1)?1:0)*(-3.581 + 4.489*Egamma - 1.137*std::pow(Egamma,2)) + ((Egamma >= 2.1)?1:0)*exp(5.742 - 2.819*Egamma);
			par[3] = ((Egamma < 1.78)?1:0)*(2.582 - 3.366*Egamma + 0.9209*std::pow(Egamma,2)) + ((Egamma >= 1.78)?1:0)*(0.778)*(1-exp(5.58 - 2.871*Egamma));
			par[4] = ((Egamma < 2.09)?1:0)*(0.8472 - 1.1185*Egamma + 0.299*std::pow(Egamma,2)) + ((Egamma >= 2.09)?1:0)*(0.9943)*(1-exp(4.945 - 2.28*Egamma));
		}
	}
	if(HypName == "sigma"){
		par[0] = -14.54 + 32.59*Egamma - 24.51*std::pow(Egamma,2)  + 7.726*std::pow(Egamma,3) - 0.881*std::pow(Egamma,4);
		par[1] = -1.99 - 0.2793*Egamma + 4.54*std::pow(Egamma,2)  - 2.765*std::pow(Egamma,3) + 0.454*std::pow(Egamma,4);
		par[2] = ((Egamma < 1.6)?1:0)*(28.94 - 40.18*Egamma + 13.34*std::pow(Egamma,2)) + ((Egamma >= 1.6)?1:0)*(-41.3 + 48.66*Egamma - 18.35*std::pow(Egamma,2) + 2.248*std::pow(Egamma,3));
		par[3] = -0.4313 + 6.246*Egamma - 9.422*std::pow(Egamma,2)  + 4.493*std::pow(Egamma,3) - 0.6512*std::pow(Egamma,4);
		par[4] = -99.51 + 202*Egamma - 147.2*std::pow(Egamma,2)  + 45.92*std::pow(Egamma,3) - 5.203*std::pow(Egamma,4);
	}
	
	TF1 *fThetaK = new TF1("fThetaK","pol4",-1,1);
	
	fThetaK->SetParameter(0,par[0]);
	fThetaK->SetParameter(1,par[1]);
	fThetaK->SetParameter(2,par[2]);
	fThetaK->SetParameter(3,par[3]);
	fThetaK->SetParameter(4,par[4]);
	
	Double_t ThetaK = acos(fThetaK->GetRandom());
	return ThetaK;
}

void genHyperon(TString HypName = "lambda", Double_t beamPol = -1, Int_t numEvents = 1000, Double_t maxPionTheta_Lab = 0.06){

	gErrorIgnoreLevel = kFatal;

	//--------------------------------------Set up Output File---------------------------------	
	remollEvent_t *newev=0;
	
	vector<remollGenericDetectorHit_t>  *newhit=0;
	Double_t newrate=0;
	remollGenericDetectorHit_t ehit, pihit, phit, khit;
	Double_t fdet = 9999;
	
	TFile *outFile = TFile::Open(Form("remollInput_%s_pol_%.2f_n%d_ThPiMax_%.2f.root",HypName.Data(),beamPol,numEvents,maxPionTheta_Lab),"RECREATE");
	
	
	outFile->cd();
	
	TTree *outTree = new TTree("T","Hyperon Events");
	TBranch *b_rate = outTree->Branch("rate", &newrate);
	TBranch *b_ev = outTree->Branch("ev", &newev);
	TBranch *b_hit = outTree->Branch("hit", &newhit);
	
	TFile *plotsFile = TFile::Open(Form("plots_%s_pol_%.2f_n%d_ThPiMax_%.2f.root",HypName.Data(),beamPol,numEvents,maxPionTheta_Lab),"RECREATE");
	
	plotsFile->cd();
	
	TH1D *hQ2_all = new TH1D("hQ2_all","hQ2; Q^{2} (GeV^{2})",100,0,25);
	TH1D *hW2_all = new TH1D("hW2_all","hW2; W^{2} (GeV^{2})",100,0,25);
	TH2D *hCosThetaK_W2_all = new TH2D("hCosThetaK_all","cos(#theta_{K, CM}) v W^{2}; cos(#theta_{K, CM}); W^{2}",360,-1,1,360,0,25);
	TH2D *hCosThetaPi_P_Hel_all = new TH2D("hCosThetaPi_P_Hel_all","cos(#theta_{#pi, Hel}) v |p_{#pi, Hel}|; cos(#theta_{#pi, Hel}); |p_{#pi, Hel}|",360,-1,1,360,0,4);
	TH2D *hCosThetaPi_P_CM_all = new TH2D("hCosThetaPi_P_CM_all","cos(#theta_{#pi, CM}) v |p_{#pi, CM}|; cos(#theta_{#pi, CM}); |p_{#pi, CM}|",360,-1,1,360,0,4);
	TH2D *hcosThetaPi_P_Lab_all = new TH2D("hcosThetaPi_P_Lab_all","cos(#theta_{#pi, Lab}) v |p_{#pi, Lab}|; cos(#theta_{#pi, Lab}); |p_{#pi, Lab}|",360,-1,1,360,0,4);
	
	TH1D *hQ2_cut = new TH1D("hQ2_cut","hQ2; Q^{2} (GeV^{2})",100,0,25);
	TH1D *hW2_cut = new TH1D("hW2_cut","hW2; W^{2} (GeV^{2})",100,0,25);
	TH2D *hCosThetaK_W2_cut = new TH2D("hCosThetaK_cut","cos(#theta_{K, CM}) v W^{2}; cos(#theta_{K, CM}); W^{2}",360,-1,1,360,0,25);
	TH2D *hCosThetaPi_P_Hel_cut = new TH2D("hCosThetaPi_P_Hel_cut","cos(#theta_{#pi, Hel}) v |p_{#pi, Hel}|; cos(#theta_{#pi, Hel}); |p_{#pi, Hel}|",360,-1,1,360,0,4);
	TH2D *hCosThetaPi_P_CM_cut = new TH2D("hCosThetaPi_P_CM_cut","cos(#theta_{#pi, CM}) v |p_{#pi, CM}|; cos(#theta_{#pi, CM}); |p_{#pi, CM}|",360,-1,1,360,0,4);
	TH2D *hcosThetaPi_P_Lab_cut = new TH2D("hcosThetaPi_P_Lab_cut","cos(#theta_{#pi, Lab}) v |p_{#pi, Lab}|; cos(#theta_{#pi, Lab}); |p_{#pi, Lab}|",360,-1,1,360,0,4);
		
	
	//--------------------------------------Generator options----------------------------------
	// To-Do: make into arguement values
	//TString HypName = "lambda";
	//Double_t beamPol = 1;
	//int numEvents = 100;
	int numThrownEvents = 0;
	//Double_t maxPionTheta_Lab = 0.06; //radians
	
	
	//----------------------------------fixed generator variables------------------------------
	// To-Do: Move to a header file
	Double_t beamE = GetBeamEnergy();
	Double_t proton_mass = 0.938;
	Double_t kaon_mass = 0.494;
	Double_t pion_mass = 0.140;
	Double_t decayAlpha = 0.732;
	TVector3 transferPol(-0.2, 0.0, 0.1);
	//TVector3 transferPol(0.0, 0.0, 0.5);
	
	
	Double_t hyperon_mass, W_min, W_max, Egam_min, Egam_max;
	
	W_max = sqrt(std::pow(proton_mass,2) + 2*proton_mass*beamE);
	Egam_max = beamE;
	
	TF1 *fEgam;

	if (HypName == "lambda"){
		hyperon_mass = 1.116;
		W_min = kaon_mass + hyperon_mass;
		Egam_min = (std::pow(W_min,2) - std::pow(proton_mass,2))/(2*proton_mass);
		fEgam = new TF1("fEgam","(gaus(0) + gaus(3) + pol2(6)) * ((x<1.8)?1:0) + (expo(9))*((x>=1.8 && x < 2.477)?1:0) + (expo(11))*((x>=2.477)?1:0)",Egam_min,Egam_max);
		fEgam->SetParameter(0,0.9500);
		fEgam->SetParameter(1,1.0699);
		fEgam->SetParameter(2,0.0800);
		fEgam->SetParameter(3,1.9994);
		fEgam->SetParameter(4,1.3502);
		fEgam->SetParameter(5,0.2442);
		fEgam->SetParameter(6,0.0027);
		fEgam->SetParameter(7,-1.0635);
		fEgam->SetParameter(8,0.8868);
		fEgam->SetParameter(9,2.1889);
		fEgam->SetParameter(10,-1.0522);
		fEgam->SetParameter(11,0.9315);
		fEgam->SetParameter(12,-0.5458);
		
	}
	else if (HypName == "sigma"){
		hyperon_mass = 1.193;
		W_min = kaon_mass + hyperon_mass;
		Egam_min = (std::pow(W_min,2) - std::pow(proton_mass,2))/(2*proton_mass);
		fEgam = new TF1("fEgam","(gaus(0) + pol2(3)) * ((x<1.6)?1:0)+(expo(6))*((x>=1.6 && x < 2.477)?1:0) + (expo(8))*((x>=2.477)?1:0)",Egam_min,Egam_max);
		fEgam->SetParameter(0,0.6828);
		fEgam->SetParameter(1,1.393);
		fEgam->SetParameter(2,0.0874);
		fEgam->SetParameter(3,-18.3100);
		fEgam->SetParameter(4,27.1200);
		fEgam->SetParameter(5,-9.1750);
		fEgam->SetParameter(6,2.1180);
		fEgam->SetParameter(7,-1.0390);
		fEgam->SetParameter(8,0.9828);
		fEgam->SetParameter(9,-0.5850);
	}
	else{
	
		cout << "ERROR: Invalid Hyperon Name" << endl;
		return;
	}
	
	 
	
	
	Double_t helMomentum = sqrt(std::pow((std::pow(hyperon_mass,2) + std::pow(proton_mass,2) - std::pow(pion_mass,2)),2) - 4*(std::pow(hyperon_mass,2))*(std::pow(proton_mass,2)))/(2*hyperon_mass);
	
	Double_t proton_helE = sqrt(std::pow(proton_mass,2) + std::pow(helMomentum,2));
	Double_t pion_helE = sqrt(std::pow(pion_mass,2) + std::pow(helMomentum,2));

	
	//-----------------------------------------------------------------------------------------
	//---------------------------------Event variables-----------------------------------------
	//-----------------------------------------------------------------------------------------
	TRandom3 r;
	
	//Kinematic variables
	Double_t recoilE, Q2_max, Q2, W2, epsilon, gamma, theta_e, phi_e, theta_K, phi_K, theta_p_prime, theta_p, phi_p, CM_Momentum, kaonE_CM, HyperonE_CM, HyperonDecayLength;
	//std::array<Double_t,2> K_angles; //To-Do: might not need To-Do it this way	
	
	//Four vectors
	TLorentzVector vecTarget_Lab, vecBeam_Lab, vecRecoilElectron_Lab, vecPhoton_Lab, vecCMFrame, vecHyperon_CM, vecHyperon_Lab, vecKaon_CM, vecKaon_Lab, vecRecoilProton_Hel, vecRecoilProton_CM, vecRecoilProton_Lab, vecPion_Hel, vecPion_CM, vecPion_Lab;
	
	//Three vectors
	TVector3 vecBoost_CMtoLab, vecBoost_HeltoCM, vecPrimaryVertex, vecSecondaryVertex;
	
	TF1 *fDecay = new TF1("fDecay", "1 - [0]*[1]*[2]*x",-1,1);
	fDecay->SetParameter(0, beamPol);
	fDecay->SetParameter(1, decayAlpha);
	fDecay->SetParameter(2, transferPol.Mag());
	
	TF1 *fGamma = new TF1("fGamma", Gamma, 0, 20, 3);

	//Event Loop		
	for(int i = 0; i < numEvents; i++){
		//do-while caps pion lab phase space for efficiency		
		//do{
			numThrownEvents++;
			
			//Throw Flat Angles
			phi_e = 2*TMath::Pi()*(r.Rndm() - 0.5);
			
			//define and sample from Q2 and W2 distribution
			W2 = std::pow(proton_mass,2) + 2*proton_mass*fEgam->GetRandom();
			
			Q2_max = (std::pow(W_max,2) - W2)/(1.0 + 0.5*proton_mass/beamE);
			//fGamma->SetRange(0,Q2_max);
			fGamma->SetRange(0,1.0);
			fGamma->SetParameter(0,W2);
			fGamma->SetParameter(1,beamE);
			fGamma->SetParameter(2,W_max);
			
			Q2 = fGamma->GetRandom();
			
			recoilE = (W_max*W_max - Q2 - W2)/(2*proton_mass);
			theta_e = 2*std::asin(std::sqrt(Q2/(4*beamE*recoilE)));
			
			//sample W-dependent Kaon angles
			
			//Set Helicity Frame 4-vectors
			phi_p = 2*TMath::Pi()*(r.Rndm() - 0.5);
			theta_p = acos(fDecay->GetRandom());
			//theta_p = theta_p + transferPol.Theta();
			
			//boost Helicity 4-vectors to CM and set other CM 4-vectors
			phi_K = 2*TMath::Pi()*(r.Rndm() - 0.5);
			theta_K = genThetaK(W2, HypName);
			
			//boost CM 4-vectors to Lab and set other 4-vectors
			
			// Set Helicity 4-vectors
			vecRecoilProton_Hel.SetPxPyPzE(helMomentum*cos(phi_p)*sin(theta_p),helMomentum*sin(phi_p)*sin(theta_p),helMomentum*cos(theta_p),proton_helE);
			vecRecoilProton_Hel.RotateY(transferPol.Theta());
			vecPion_Hel.SetE(pion_helE);
			vecPion_Hel.SetVect(-1*vecRecoilProton_Hel.Vect());
			
			
			// Set CM 4-vectors
			CM_Momentum = std::sqrt(std::pow(W2 + std::pow(kaon_mass,2) - std::pow(hyperon_mass,2),2) - 4*W2*std::pow(kaon_mass,2))/(2*std::sqrt(W2));
			kaonE_CM = std::sqrt(std::pow(kaon_mass,2) + std::pow(CM_Momentum,2));
			HyperonE_CM = std::sqrt(std::pow(hyperon_mass,2) + std::pow(CM_Momentum,2));
			
			vecKaon_CM.SetPxPyPzE(CM_Momentum*cos(phi_K)*sin(theta_K),CM_Momentum*sin(phi_K)*sin(theta_K),CM_Momentum*cos(theta_K),kaonE_CM);
			vecHyperon_CM.SetE(HyperonE_CM);
			vecHyperon_CM.SetVect(-1*vecKaon_CM.Vect());
			
			// Set Lab 4-vectors
			vecTarget_Lab.SetPxPyPzE(0,0,0,proton_mass);
			vecBeam_Lab.SetPxPyPzE(0,0,beamE,beamE);
			vecRecoilElectron_Lab.SetPxPyPzE(recoilE*cos(phi_e)*sin(theta_e),recoilE*sin(phi_e)*sin(theta_e),recoilE*cos(theta_e),recoilE);
			
			vecPhoton_Lab = vecBeam_Lab - vecRecoilElectron_Lab;
			
			//Boost CM Frame 4-vectors to Lab Frame
			vecCMFrame = vecTarget_Lab + vecPhoton_Lab;
			vecBoost_CMtoLab = vecCMFrame.BoostVector();
			vecHyperon_Lab = vecHyperon_CM;
			vecKaon_Lab = vecKaon_CM;
			vecHyperon_Lab.Boost(vecBoost_CMtoLab);
			vecKaon_Lab.Boost(vecBoost_CMtoLab);
			
			//Boost Hyperon Helicity Frame 4-vectors to Lab Frame
			vecBoost_HeltoCM = vecHyperon_CM.BoostVector();
			vecRecoilProton_CM = vecRecoilProton_Hel;
			vecPion_CM = vecPion_Hel;
			vecRecoilProton_CM.Boost(vecBoost_HeltoCM);
			vecPion_CM.Boost(vecBoost_HeltoCM);
			
			vecRecoilProton_Lab = vecRecoilProton_CM;
			vecPion_Lab = vecPion_CM;
			vecPion_Lab.Boost(vecBoost_CMtoLab);
			vecRecoilProton_Lab.Boost(vecBoost_CMtoLab);
			
			hQ2_all->Fill(Q2);
			hW2_all->Fill(W2);
			hCosThetaK_W2_all->Fill(vecKaon_CM.CosTheta(),W2);
			hCosThetaPi_P_Hel_all->Fill(vecPion_Hel.CosTheta(),vecPion_Hel.P());
			hCosThetaPi_P_CM_all->Fill(vecPion_CM.CosTheta(),vecPion_CM.P());
			hcosThetaPi_P_Lab_all->Fill(vecPion_Lab.CosTheta(),vecPion_Lab.P());
									
		//}while(vecPion_Lab.Theta() > maxPionTheta_Lab);	
		
		//Sample Target Vertex
		vecPrimaryVertex.SetXYZ(0,0,-5445);
			
		//Sample Hyperon Decay Vertex
		HyperonDecayLength = lambdaDecayLength(vecHyperon_Lab.P());
		vecSecondaryVertex = vecHyperon_Lab.Vect();
		vecSecondaryVertex.SetMag(HyperonDecayLength);
		vecSecondaryVertex = vecSecondaryVertex + vecPrimaryVertex;
			
						
		//write event to remoll format tree
		hQ2_cut->Fill(Q2);
		hW2_cut->Fill(W2);
		hCosThetaK_W2_cut->Fill(vecKaon_CM.CosTheta(),W2);
		hCosThetaPi_P_Hel_cut->Fill(vecPion_Hel.CosTheta(),vecPion_Hel.P());
		hCosThetaPi_P_CM_cut->Fill(vecPion_CM.CosTheta(),vecPion_CM.P());
		hcosThetaPi_P_Lab_cut->Fill(vecPion_Lab.CosTheta(),vecPion_Lab.P());
			
		newev->A = vecPion_Hel.CosTheta();
		newev->Am = vecPion_CM.CosTheta();
		newev->xs = vecPion_Lab.CosTheta();
		newev->Q2 = Q2;
		newev->W2 = W2;
		newev->thcom = cos(theta_e);
		newev->beamp = beamE;
		
		ehit.det = fdet;
		ehit.pid = 11;
		ehit.x = vecPrimaryVertex.X();
		ehit.y = vecPrimaryVertex.Y();
		ehit.z = vecPrimaryVertex.Z();
		ehit.px = vecRecoilElectron_Lab.Px();
		ehit.py = vecRecoilElectron_Lab.Py();
		ehit.pz = vecRecoilElectron_Lab.Pz();
		newhit->push_back(ehit);
		
		pihit.det = fdet;
		pihit.pid = -211;
		pihit.x = vecSecondaryVertex.X();
		pihit.y = vecSecondaryVertex.Y();
		pihit.z = vecSecondaryVertex.Z();
		pihit.px = vecPion_Lab.Px();
		pihit.py = vecPion_Lab.Py();
		pihit.pz = vecPion_Lab.Pz();
		newhit->push_back(pihit);
		
		phit.det = fdet;
		phit.pid = 2212;
		phit.x = vecSecondaryVertex.X();
		phit.y = vecSecondaryVertex.Y();
		phit.z = vecSecondaryVertex.Z();
		phit.px = vecRecoilProton_Lab.Px();
		phit.py = vecRecoilProton_Lab.Py();
		phit.pz = vecRecoilProton_Lab.Pz();
		newhit->push_back(phit);
		
		khit.det = fdet;
		khit.pid = 321;
		khit.x = vecPrimaryVertex.X();
		khit.y = vecPrimaryVertex.Y();
		khit.z = vecPrimaryVertex.Z();
		khit.px = vecKaon_Lab.Px();
		khit.py = vecKaon_Lab.Py();
		khit.pz = vecKaon_Lab.Pz();
		newhit->push_back(khit);
		
		outTree->Fill();
		newhit->clear();
		
		//if(i%100 == 100){
			//std::cout << "event " << i << " accepted" << std::endl;
		//}
	}
	
	outFile->cd();
	
	outTree->Write();
	outFile->Close();
	delete outFile;
	
	
	plotsFile->cd();
	
	hQ2_all->Write();
	hW2_all->Write();
	hCosThetaK_W2_all->Write();
	hCosThetaPi_P_Hel_all->Write();
	hCosThetaPi_P_CM_all->Write();
	hcosThetaPi_P_Lab_all->Write();
	
	hQ2_cut->Write();
	hW2_cut->Write();
	hCosThetaK_W2_cut->Write();
	hCosThetaPi_P_Hel_cut->Write();
	hCosThetaPi_P_CM_cut->Write();
	hcosThetaPi_P_Lab_cut->Write();
	
	plotsFile->Close();
	
	std::cout << "number of events thrown = " << numThrownEvents << std::endl;
	/*
	Loop through events and set proper rate based on number of events skipped in previous event loop
	for(int i = 0; i < numEvents; i++){
	}
	*/
}









































