#include "../dsp/TeacherParameterAdapter.h"
#include "../dsp/LabController.h"

#include <cassert>

class AdapterTestPlugin final : public mpc::Plugin
{
public:
    AdapterTestPlugin() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("level", "Level", 0.0f, 100.0f, 25.0f, "%", 0));
        addParam(mpc::choiceParam("wave", "Wave", {"Sine", "Saw", "Square"}, 0));
        addParam(mpc::boolParam("sync", "Sync", false));
        addParam(mpc::intParam("octave", "Octave", -2, 2, 0));
        addParam(mpc::logParam("frequency", "Frequency", 20.0f, 2000.0f, 110.0f, "Hz", 0));
    }
    void process(mpc::ProcessContext&) override {}
private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "Teacher Adapter Test";
        info.isInstrument = true;
        return info;
    }
};

int main()
{
    AdapterTestPlugin plugin;
    dubstep::TeacherParameterAdapter adapter(plugin);

    const dubstep::TeacherParameterAdapter::Target targets[] = {
        {0, dubstep::TeacherParameterAdapter::TargetKind::Numeric, 80.0f, nullptr, false},
        {1, dubstep::TeacherParameterAdapter::TargetKind::Choice, 0.0f, "Square", false},
        {2, dubstep::TeacherParameterAdapter::TargetKind::Boolean, 0.0f, nullptr, true},
        {3, dubstep::TeacherParameterAdapter::TargetKind::Numeric, -1.0f, nullptr, false}
    };
    assert(adapter.apply(targets, 4));
    assert(plugin.get(0) == 80.0f);
    assert(plugin.get(1) == 2.0f);
    assert(plugin.get(2) == 1.0f);
    assert(plugin.get(3) == -1.0f);

    const dubstep::TeacherParameterAdapter::Target invalidBatch[] = {
        {0, dubstep::TeacherParameterAdapter::TargetKind::Numeric, 10.0f, nullptr, false},
        {1, dubstep::TeacherParameterAdapter::TargetKind::Choice, 0.0f, "Missing", false}
    };
    assert(!adapter.apply(invalidBatch, 2));
    assert(plugin.get(0) == 80.0f); // Entire batch rejected without partial writes.

    float snapshot[5]{};
    assert(adapter.capture(snapshot, 5));
    assert(snapshot[0] == 80.0f && snapshot[1] == 2.0f && snapshot[2] == 1.0f && snapshot[4] >= 20.0f && snapshot[4] <= 2000.0f);
    plugin.set(0, 5.0f);
    plugin.set(1, 0.0f);
    plugin.set(2, 0.0f);
    assert(adapter.restore(snapshot, 5));
    assert(plugin.get(0) == 80.0f && plugin.get(1) == 2.0f && plugin.get(2) == 1.0f);

    const float badSnapshot[] = {50.0f, 9.0f, 0.0f, 0.0f, 110.0f};
    assert(!adapter.restore(badSnapshot, 5));
    assert(plugin.get(0) == 80.0f); // Invalid snapshot is rejected atomically.

    // Exercise Lab through the same pinned SDK parameter bridge, not a fake bridge.
    dubstep::LabController<dubstep::TeacherParameterAdapter> lab(adapter);
    assert(lab.begin());
    assert(lab.saveA());
    dubstep::LabParameterSpec labSpecs[5]{};
    assert(adapter.describeLabParameters(labSpecs, 5));
    assert(labSpecs[0].kind == dubstep::LabParameterKind::Float);
    assert(labSpecs[1].kind == dubstep::LabParameterKind::Choice && labSpecs[1].choiceCount == 3);
    assert(labSpecs[2].kind == dubstep::LabParameterKind::Boolean);
    assert(labSpecs[3].kind == dubstep::LabParameterKind::Integer);
    assert(labSpecs[4].kind == dubstep::LabParameterKind::Float &&
           labSpecs[4].minimum == 20.0f && labSpecs[4].maximum == 2000.0f);
    const std::uint8_t selected[] = {0, 1, 2};
    assert(lab.mutateSelected(selected, 3, 1.0f, 0x13579bdfu));
    const float mutatedLevel = plugin.get(0);
    const float mutatedWave = plugin.get(1);
    const float mutatedSync = plugin.get(2);
    assert(plugin.get(3) == -1.0f); // Unselected parameter is untouched.
    assert(mutatedLevel != 80.0f || mutatedWave != 2.0f || mutatedSync != 1.0f);
    assert(lab.undo());
    assert(plugin.get(0) == 80.0f && plugin.get(1) == 2.0f && plugin.get(2) == 1.0f);
    assert(lab.redo());
    assert(plugin.get(0) == mutatedLevel && plugin.get(1) == mutatedWave &&
           plugin.get(2) == mutatedSync);
    assert(lab.saveB());
    assert(lab.recallA());
    assert(plugin.get(0) == 80.0f && plugin.get(1) == 2.0f && plugin.get(2) == 1.0f);
    assert(lab.recallB());
    assert(plugin.get(0) == mutatedLevel && plugin.get(1) == mutatedWave &&
           plugin.get(2) == mutatedSync);
    lab.end();
    return 0;
}
