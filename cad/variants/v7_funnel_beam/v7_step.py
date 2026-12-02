import cadquery as cq
from OCP.STEPCAFControl import STEPCAFControl_Reader
from OCP.TDocStd import TDocStd_Document
from OCP.TCollection import TCollection_ExtendedString
from OCP.XCAFDoc import XCAFDoc_DocumentTool
from OCP.TDF import TDF_LabelSequence
from OCP.TDataStd import TDataStd_Name
def v7_part(name, step='cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step'):
    doc = TDocStd_Document(TCollection_ExtendedString("d")); r = STEPCAFControl_Reader(); r.SetNameMode(True)
    r.ReadFile(step); r.Transfer(doc); st = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main())
    labs, ch = TDF_LabelSequence(), TDF_LabelSequence(); st.GetFreeShapes(labs); st.GetComponents_s(labs.Value(1), ch)
    for i in range(1, ch.Length() + 1):
        a = TDataStd_Name()
        n = a.Get().ToExtString() if ch.Value(i).FindAttribute(TDataStd_Name.GetID_s(), a) else "?"
        if n.split(" <")[0] == name:
            return cq.Shape.cast(st.GetShape_s(ch.Value(i)))
