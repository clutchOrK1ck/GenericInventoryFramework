## Overview

Inventory systems have been omnipresent in video games since the earliest days of gaming. They can be simple enough that implementation can be performed for each new project's needs, or they can be complex to the degree that their related mechanics represent a substantial part of a game's codebase. This generic inventory framework allows you to build inventory systems of arbitrary complexity with little development overhead. Here is an overview of currently supported features:

<table>
  <thead>
    <tr>
      <th>Feature</th>
      <th>Feature Explanation</th>
      <th align="center">Status</th>
      <th>Status Commentary</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>🧩 Spatial layouts</td>
      <td>Items are organized spatially - for example in a grid, in named slots, or any other exotic spatial organization</td>
      <td align="center" valign="middle">✅</td>
      <td>You define spatial layouts in C++ using interfaces provided by the plugin, and they integrate seamlessly with the inventory framework. The plugin provides the grid layout out of the box</td>
    </tr>
    <tr>
      <td>🌐 Networking</td>
      <td>Item lists, items' properties and related changes are propagated over the network</td>
      <td align="center" valign="middle">✅</td>
      <td>Fully networked</td>
    </tr>
    <tr>
      <td>💾 Savegame</td>
      <td>Saving inventory state (contained items and their properties)</td>
      <td align="center" valign="middle">✅</td>
      <td>Each inventory component produces a snapshot that you can use in your save-game system</td>
    </tr>
    <tr>
      <td>🏷️ Static properties</td>
      <td>Static properties might include an item icon, a static description and such</td>
      <td align="center" valign="middle">✅</td>
      <td>You define your items as Blueprints or native classes, so you can naturally define static properties of any type</td>
    </tr>
    <tr>
      <td>⚡ Dynamic properties</td>
      <td>An item's dynamic properties might include durability, buffs, sockets, etc.</td>
      <td align="center" valign="middle">✅</td>
      <td>Dynamic properties are defined in C++ and include primitive types AND any structs (USTRUCT)</td>
    </tr>
    <tr>
      <td>🔄 Inventory actions</td>
      <td>Allow players and NPCs to move items inside and between inventories and to drop and pick them up</td>
      <td align="center" valign="middle">✅</td>
      <td>You define inventory actions natively. The plugin provides a number of standard actions (moving items, dropping, etc.)</td>
    </tr>
    <tr>
      <td>⬇️ Dropping</td>
      <td>Dropping items from inventory into the world, whereby a world actor counterpart is spawned</td>
      <td align="center" valign="middle">✅</td>
      <td>You can customize dropping mechanics through Blueprint customization. The plugin provides the basis</td>
    </tr>
    <tr>
      <td>🛠️ Blueprint support</td>
      <td>Read-write access to inventories + inventory actions from Blueprints</td>
      <td align="center" valign="middle">✅</td>
      <td>The plugin is Blueprint-first, but you have to use Cpp for certain functionality (dynamic properties, custom spatial layouts). You can easily leverage AI for this purpose though.</td>
    </tr>
    <tr>
      <td>🖼️ Widgets</td>
      <td>Ready-to-use inventory widgets</td>
      <td align="center" valign="middle">❌</td>
      <td>The plugin provides some base classes, but each game needs to implement its own widgets</td>
    </tr>
    <tr>
      <td>🗄️ Storage types</td>
      <td>Storage types can define which items are accepted by a storage container and can define other properties</td>
      <td align="center" valign="middle">✅</td>
      <td>You define storage types as Blueprints and reference them from an inventory</td>
    </tr>
    <tr>
      <td>📦 Sub-containers</td>
      <td>An item that can itself contain items that can themselves contain items that... (recursive)</td>
      <td align="center" valign="middle">✅</td>
      <td>Yes, items can contain items and so on, recursively</td>
    </tr>
  </tbody>
</table>

*Missing a feature? Reach out! There is a high chance I will add it!*

## Current status

The plugin is currently in beta. Not all functionality had been thoroughly tested yet, and functionality will surely be added in the future. Some existing public API may slightly change as well. Stay tuned for updates.

## Contributing

Contributions to GenericInventoryFramework are welcome. Bug reports, feature
requests, documentation improvements, and Unreal Engine examples are all helpful.

- **Found a bug?** [Open an issue](https://github.com/clutchOrK1ck/GenericInventoryFramework/issues).
  Include your Unreal Engine version and the steps to reproduce it.
- **Missing a feature?** [Open an issue](https://github.com/clutchOrK1ck/GenericInventoryFramework/issues)
  and describe what you’re trying to build.
- **Want to contribute a change?** Fork the repository, make your changes on a
  branch, and open a pull request. For larger changes, open an issue first
  so we can discuss the approach.
- **Want to work directly in the repository?** Open an issue describing what
  you would like to work on. If we agree on the scope, I can invite you as a GitHub
  collaborator so you can push branches to this repository and open pull requests.