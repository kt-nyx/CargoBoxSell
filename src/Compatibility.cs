// SPDX-License-Identifier: GPL-3.0-or-later
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;

namespace CargoBoxSell;

internal static class Compatibility
{
    // Resolve the actual method and field signatures compiled into this DLL,
    // including sale code that .NET normally only resolves on the first sale.
    // This reads our plugin, never a version-specific table of game addresses.
    public static void CheckReferences()
    {
        var module = typeof(Plugin).Module;
        using var file = File.OpenRead(module.FullyQualifiedName);
        using var image = new PEReader(file);
        var metadata = image.GetMetadataReader();
        foreach (var handle in metadata.MemberReferences)
        {
            var member = metadata.GetMemberReference(handle);
            if (member.Parent.Kind != HandleKind.TypeReference) continue;
            var type = metadata.GetTypeReference((TypeReferenceHandle)member.Parent);
            while (type.ResolutionScope.Kind == HandleKind.TypeReference)
                type = metadata.GetTypeReference((TypeReferenceHandle)type.ResolutionScope);
            if (metadata.GetString(type.Namespace) is "MoonCleaners" or "MoonFramework" or "UnityEngine"
                or "UnityEngine.InputSystem" or "Il2CppSystem")
                module.ResolveMember(MetadataTokens.GetToken(handle));
        }
    }
}
