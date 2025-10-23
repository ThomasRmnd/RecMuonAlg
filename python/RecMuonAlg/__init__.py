import Sniper as sn
import types
sn.loadDll("libCLHEPDict.so")
sn.loadDll("libRecMuonAlg.so")

def useRecTool(self, name):
    rectool = self.createTool(name)
    self.property("RecTool").set(name)
    self.rectool=rectool

def useLoader(self, name):
    loader = self.createTool(name)
    self.property("Loader").set(name)
    self.loader=loader

def createAlg(task, name="RecMuonAlg"):
    alg = task.createAlg(name)
    alg.useRecTool=types.MethodType(useRecTool, alg)
    alg.useLoader=types.MethodType(useLoader, alg)
    return  alg
    
