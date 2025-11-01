	public IEnumerator Generate()
	{
		this.levelCreated = false;
		this.levelInProgress = true;
		Stopwatch sw = new Stopwatch();
		sw.Start();
		this.controlledRNG = new Random(Singleton<CoreGameManager>.Instance.Seed());
		Debug.Log(string.Concat(new string[]
		{
			"Generating level ",
			this.ec.name,
			this.seedOffset.ToString(),
			" with seed:",
			Singleton<CoreGameManager>.Instance.Seed().ToString()
		}));
		this.ec.SetTileInstantiation(false);
		this.generateAtlases = false;
		yield return null;
		yield return null;
		this.ec.npcsToSpawn = new List<NPC>();
		List<SceneObject> list = new List<SceneObject>();
		list.AddRange(this.scene.previousLevels);
		list.Add(this.scene);
		foreach (SceneObject sceneObject in list)
		{
			foreach (NPC npc in sceneObject.forcedNpcs)
			{
				this.ec.npcsToSpawn.Add(npc);
			}
			List<WeightedNPC> list2 = new List<WeightedNPC>(sceneObject.potentialNPCs);
			foreach (NPC npc2 in this.ec.npcsToSpawn)
			{
				for (int k = 0; k < list2.Count; k++)
				{
					if (list2[k].selection == npc2)
					{
						list2.RemoveAt(k);
						k--;
					}
				}
			}
			int num = 0;
			while (num < sceneObject.additionalNPCs && list2.Count > 0)
			{
				NPC npc3 = WeightedSelection<NPC>.ControlledRandomSelectionList(WeightedNPC.Convert(list2), this.controlledRNG);
				this.ec.npcsToSpawn.Add(npc3);
				for (int l = 0; l < list2.Count; l++)
				{
					if (list2[l].selection == npc3)
					{
						list2.RemoveAt(l);
						l--;
					}
				}
				num++;
			}
		}
		foreach (NPC npc4 in this.ld.forcedNpcs)
		{
			this.ec.npcsToSpawn.Add(npc4);
		}
		if (this.ld.potentialBaldis.Length != 0)
		{
			List<NPC> npcsToSpawn = this.ec.npcsToSpawn;
			WeightedSelection<NPC>[] potentialBaldis = this.ld.potentialBaldis;
			npcsToSpawn.Add(WeightedSelection<NPC>.ControlledRandomSelection(potentialBaldis, this.controlledRNG));
		}
		this.controlledRNG = new Random(Singleton<CoreGameManager>.Instance.Seed() + this.seedOffset);
		this.levelSize = new IntVector2(this.controlledRNG.Next(this.ld.minSize.x, this.ld.maxSize.x + 1) + this.ld.outerEdgeBuffer * 2, this.controlledRNG.Next(this.ld.minSize.z, this.ld.maxSize.z + 1) + this.ld.outerEdgeBuffer * 2);
		if (this.levelSize.x > 256 || this.levelSize.z > 256)
		{
			Debug.LogWarning(string.Format("Level size in at least one dimension was greater than 256 at {0},{1}! Cancelling level generation", this.levelSize.x, this.levelSize.z));
			yield break;
		}
		if (this.controlledRNG.Next(0, 2) == 1)
		{
			int x2 = this.levelSize.x;
			this.levelSize.x = this.levelSize.z;
			this.levelSize.z = x2;
		}
		this.ec.InitializeCells(this.levelSize);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.levelSize = this.levelSize;
		this.ec.InitializeHeap();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.standardDarkLevel = this.ld.standardDarkLevel;
		this.ec.InitializeLighting();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		base.CreateMap();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.plots.Clear();
		this.halls.Clear();
		this.doorPlacements.Clear();
		this.pickups.Clear();
		int plotCount = this.controlledRNG.Next(this.ld.minPlots, this.ld.maxPlots + 1);
		int hallsToRemove = this.controlledRNG.Next(this.ld.minHallsToRemove, this.ld.maxHallsToRemove + 1);
		this.controlledRNG.Next(this.ld.minSideHallsToRemove, this.ld.maxSideHallsToRemove + 1);
		int hallsToAdd = this.controlledRNG.Next(this.ld.minReplacementHalls, this.ld.maxReplacementHalls + 1);
		List<ItemObject> lootTable = new List<ItemObject>();
		lootTable.AddRange(this.ld.forcedItems);
		Random itemRng = new Random();
		WeightedItemObject[] array2 = new WeightedItemObject[this.ld.potentialItems.Length];
		for (int m = 0; m < this.ld.potentialItems.Length; m++)
		{
			array2[m] = new WeightedItemObject();
			array2[m].selection = this.ld.potentialItems[m].selection;
			array2[m].weight = this.ld.potentialItems[m].weight;
		}
		int n = 0;
		while (n < this.ld.maxItemValue)
		{
			WeightedSelection<ItemObject>[] array3 = array2;
			int num2 = WeightedSelection<ItemObject>.ControlledRandomIndex(array3, itemRng);
			lootTable.Add(array2[num2].selection);
			n += lootTable[lootTable.Count - 1].value;
			array2[num2].weight = Mathf.Max(array2[num2].weight - Mathf.RoundToInt((float)array2[num2].weight * this.ld.duplicateItemWeightReduction), 1);
		}
		int eventCount = this.controlledRNG.Next(this.ld.minEvents, this.ld.maxEvents);
		List<WeightedRandomEvent> potentialEvents = new List<WeightedRandomEvent>(this.ld.randomEvents);
		List<RandomEvent> eventsToLaunch = new List<RandomEvent>();
		List<RandomEvent> events = new List<RandomEvent>();
		RandomEvent timeOutEvent = this.ld.timeOutEvent;
		int i = 0;
		int j;
		while (i < eventCount && potentialEvents.Count > 0)
		{
			RandomEvent randomEvent = WeightedSelection<RandomEvent>.ControlledRandomSelectionList(WeightedRandomEvent.Convert(potentialEvents), this.controlledRNG);
			eventsToLaunch.Add(randomEvent);
			for (int num3 = 0; num3 < potentialEvents.Count; num3++)
			{
				if (potentialEvents[num3].selection == randomEvent)
				{
					potentialEvents.RemoveAt(num3);
					num3--;
				}
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
			i = j + 1;
		}
		foreach (RandomEvent randomEvent2 in eventsToLaunch)
		{
			RandomEvent randomEvent3 = Object.Instantiate<RandomEvent>(randomEvent2, this.ec.transform);
			randomEvent3.Initialize(this.ec, this.controlledRNG);
			randomEvent3.SetEventTime(new Random(Random.Range(0, int.MaxValue)));
			events.Add(randomEvent3);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<RandomEvent>.Enumerator enumerator3 = default(List<RandomEvent>.Enumerator);
		if (timeOutEvent != null)
		{
			timeOutEvent = Object.Instantiate<RandomEvent>(timeOutEvent, this.ec.transform);
			timeOutEvent.Initialize(this.ec, this.controlledRNG);
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		List<StructureWithParameters> structuresToGenerate = new List<StructureWithParameters>();
		List<StructureBuilder> initializedStructures = new List<StructureBuilder>();
		new List<StructureBuilderData>();
		List<WeightedStructureWithParameters> list3 = new List<WeightedStructureWithParameters>(this.ld.potentialStructures);
		int num4 = this.controlledRNG.Next(this.ld.minSpecialBuilders, this.ld.maxSpecialBuilders);
		int num5 = 0;
		while (num5 < num4 && list3.Count > 0)
		{
			int num6 = WeightedSelection<StructureWithParameters>.ControlledRandomIndexList(WeightedStructureWithParameters.Convert(list3), this.controlledRNG);
			structuresToGenerate.Add(list3[num6].selection);
			list3.RemoveAt(num6);
			num5++;
		}
		structuresToGenerate.AddRange(this.ld.forcedStructures);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		WeightedSelection<Texture2D>[] array4 = this.ld.hallWallTexs;
		Texture2D hallWallTex = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
		array4 = this.ld.hallFloorTexs;
		Texture2D hallFloorTex = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
		array4 = this.ld.hallCeilingTexs;
		Texture2D hallCeilingTex = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
		WeightedSelection<Transform>[] array5 = this.ld.hallLights;
		Transform hallLight = WeightedSelection<Transform>.ControlledRandomSelection(array5, this.controlledRNG);
		Texture2D[] groupWallTexture = new Texture2D[this.ld.roomGroup.Length];
		Texture2D[] groupFloorTexture = new Texture2D[this.ld.roomGroup.Length];
		Texture2D[] groupCeilingTexture = new Texture2D[this.ld.roomGroup.Length];
		Transform[] groupLight = new Transform[this.ld.roomGroup.Length];
		for (int num7 = 0; num7 < this.ld.roomGroup.Length; num7++)
		{
			Texture2D[] array6 = groupWallTexture;
			int num8 = num7;
			array4 = this.ld.roomGroup[num7].wallTexture;
			array6[num8] = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
			Texture2D[] array7 = groupFloorTexture;
			int num9 = num7;
			array4 = this.ld.roomGroup[num7].floorTexture;
			array7[num9] = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
			Texture2D[] array8 = groupCeilingTexture;
			int num10 = num7;
			array4 = this.ld.roomGroup[num7].ceilingTexture;
			array8[num10] = WeightedSelection<Texture2D>.ControlledRandomSelection(array4, this.controlledRNG);
			Transform[] array9 = groupLight;
			int num11 = num7;
			array5 = this.ld.roomGroup[num7].light;
			array9[num11] = WeightedSelection<Transform>.ControlledRandomSelection(array5, this.controlledRNG);
		}
		int specialRoomsCount = this.controlledRNG.Next(this.ld.minSpecialRooms, this.ld.maxSpecialRooms + 1);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		RoomController bufferTiles = Object.Instantiate<RoomController>(this.roomControllerPre, this.ec.transform);
		bufferTiles.transform.name = "Buffer Tiles";
		bufferTiles.ec = this.ec;
		if (this.ld.includeBuffers)
		{
			bufferTiles.type = RoomType.Room;
		}
		else
		{
			bufferTiles.type = RoomType.Null;
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		int northEdgeBuffer = this.ld.outerEdgeBuffer;
		int eastEdgeBuffer = this.ld.outerEdgeBuffer;
		int southEdgeBuffer = this.ld.outerEdgeBuffer;
		int westEdgeBuffer = this.ld.outerEdgeBuffer;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int z = 0; z < this.levelSize.z; z = j + 1)
			{
				if (i < westEdgeBuffer || this.levelSize.x - i <= eastEdgeBuffer || z < southEdgeBuffer || this.levelSize.z - z <= northEdgeBuffer)
				{
					this.ec.CreateCell(this.placeholderTileVal, bufferTiles.transform, new IntVector2(i, z), bufferTiles);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = z;
			}
			j = i;
		}
		foreach (StructureWithParameters structureWithParameters in structuresToGenerate)
		{
			initializedStructures.Add(Object.Instantiate<StructureBuilder>(structureWithParameters.prefab));
			initializedStructures[initializedStructures.Count - 1].Initialize(this.ec, structureWithParameters.parameters);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<StructureWithParameters>.Enumerator enumerator4 = default(List<StructureWithParameters>.Enumerator);
		this.halls.Add(null);
		base.CreateArea(this.halls, RoomType.Hall, RoomCategory.Hall, 0, new IntVector2(0, 0), new IntVector2(this.levelSize.x, this.levelSize.z), false);
		base.TextureArea(this.halls[0], hallWallTex, hallFloorTex, hallCeilingTex);
		this.halls[0].lightPre = hallLight;
		this.halls[0].acceptsExits = true;
		this.halls[0].doorMats = this.ld.standardDoorMat;
		this.ec.mainHall = this.halls[0];
		foreach (StructureBuilder structureBuilder in initializedStructures)
		{
			structureBuilder.PreHallPrep(this, this.controlledRNG);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<StructureBuilder>.Enumerator enumerator5 = default(List<StructureBuilder>.Enumerator);
		this.roomSpawnWeightDijkstraMap = new DijkstraMap(this.ec, PathType.Const, int.MaxValue, Array.Empty<Transform>());
		this.specialRooms = new List<RoomController>();
		for (i = 0; i < specialRoomsCount; i = j + 1)
		{
			base.UpdatePotentialSpawnsForPlots(this.ld.specialRoomsStickToEdge);
			WeightedSelection<RoomAsset>[] array10 = this.ld.potentialSpecialRooms;
			RoomController roomController;
			this.RandomlyPlaceRoom(WeightedSelection<RoomAsset>.ControlledRandomSelection(array10, this.controlledRNG), false, out roomController);
			this.specialRooms.Add(roomController);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (StructureBuilder structureBuilder2 in initializedStructures)
		{
			structureBuilder2.PostSpecialRoomPrep(this, this.controlledRNG);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator5 = default(List<StructureBuilder>.Enumerator);
		base.UpdatePotentialSpawnsForPlots(false);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		i = 0;
		while (i < plotCount && this.potentialRoomSpawns.Count > 0)
		{
			this.plots.Add(null);
			base.CreateArea(this.plots, RoomType.Room, RoomCategory.Null, i, WeightedSelection<RoomSpawn>.ControlledRandomSelectionList(WeightedRoomSpawn.Convert(this.potentialRoomSpawns), this.controlledRNG).position, new IntVector2(this.levelSize.x, this.levelSize.z), true);
			base.UpdatePotentialSpawnsForPlots(false);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
			i = j + 1;
		}
		List<RoomController> plotsToExpand = new List<RoomController>(this.plots);
		while (plotsToExpand.Count > 0)
		{
			for (i = 0; i < plotsToExpand.Count; i = j + 1)
			{
				List<Direction> possibleDirections = base.GetPossibleDirections(plotsToExpand[i], 1);
				if (possibleDirections.Count > 0)
				{
					base.ExpandArea(plotsToExpand[i], possibleDirections[this.controlledRNG.Next(possibleDirections.Count)]);
				}
				else
				{
					plotsToExpand[i].expandable = false;
					plotsToExpand.RemoveAt(i);
					i--;
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = i;
			}
		}
		List<HallJunction> junctions = new List<HallJunction>();
		bool[,] foundJunctionPositions = new bool[this.levelSize.x, this.levelSize.z];
		foreach (RoomController roomController2 in this.plots)
		{
			foreach (IntVector2 intVector in base.GetPlotCorners(roomController2))
			{
				if (!foundJunctionPositions[intVector.x, intVector.z])
				{
					junctions.Add(new HallJunction(intVector));
					foundJunctionPositions[intVector.x, intVector.z] = true;
				}
			}
		}
		yield return null;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int z = 0; z < this.levelSize.z; z = j + 1)
			{
				IntVector2 intVector2 = new IntVector2(i, z);
				if (this.ec.cells[intVector2.x, intVector2.z].Null && (base.ProximityCheck(intVector2, RoomType.Room, 2) || this.ld.fillEmptySpace))
				{
					this.ec.CreateCell(this.placeholderTileVal, this.halls[0].transform, intVector2, this.halls[0]);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = z;
			}
			j = i;
		}
		base.DestroyRoom(bufferTiles);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		while (this.plots.Count > 0)
		{
			base.DestroyRoom(this.plots[0]);
			this.plots.RemoveAt(0);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<Hallway> connectedHallways = new List<Hallway>();
		foreach (HallJunction hallJunction in junctions)
		{
			base.FindJunctionConnections(hallJunction, new List<HallJunction>(junctions), connectedHallways, foundJunctionPositions);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<HallJunction>.Enumerator enumerator8 = default(List<HallJunction>.Enumerator);
		List<Hallway> potentialHallwaysToRemove = new List<Hallway>(connectedHallways);
		yield return null;
		i = 0;
		while (i < hallsToRemove && potentialHallwaysToRemove.Count > 0)
		{
			int num12 = this.controlledRNG.Next(0, potentialHallwaysToRemove.Count);
			List<Hallway> list4 = new List<Hallway>(connectedHallways);
			list4.Remove(potentialHallwaysToRemove[num12]);
			if (base.RemoveHallwayIfPossible(potentialHallwaysToRemove[num12], list4))
			{
				connectedHallways.Remove(potentialHallwaysToRemove[num12]);
			}
			else
			{
				i--;
			}
			potentialHallwaysToRemove.RemoveAt(num12);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
			i = j + 1;
		}
		this.previousRoomSpawnPositions.Clear();
		if (this.ld.potentialPostPlotSpecialHalls.Length != 0)
		{
			i = 0;
			while (i < this.ld.maxPostPlotSpecialHalls && (i < this.ld.minPostPlotSpecialHalls || this.controlledRNG.NextDouble() < (double)this.ld.postPlotSpecialHallChance))
			{
				base.UpdatePotentialSpawnsForSpecialHalls();
				WeightedSelection<RoomAsset>[] array10 = this.ld.potentialPostPlotSpecialHalls;
				this.RandomlyPlaceRoom(WeightedSelection<RoomAsset>.ControlledRandomSelection(array10, this.controlledRNG), this.halls[0]);
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = i;
				i = j + 1;
			}
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		yield return null;
		RoomController cornerBuffers = null;
		List<Cell> potentialStartingPoints = new List<Cell>();
		for (i = 0; i < hallsToAdd; i = j + 1)
		{
			if (cornerBuffers != null)
			{
				base.DestroyRoom(cornerBuffers);
			}
			cornerBuffers = Object.Instantiate<RoomController>(this.roomControllerPre, this.ec.transform);
			cornerBuffers.transform.name = "CornerBuffers";
			cornerBuffers.category = RoomCategory.Buffer;
			cornerBuffers.ec = this.ec;
			int z = 4;
			for (int x = 0; x < this.levelSize.x; x = j + 1)
			{
				for (int z2 = 0; z2 < this.levelSize.z; z2 = j + 1)
				{
					if (this.ec.cells[x, z2].Null)
					{
						IntVector2 intVector3 = new IntVector2(x, z2);
						if ((this.ec.BufferTileInDirectionCheck(intVector3, Direction.North, z) || this.ec.BufferTileInDirectionCheck(intVector3, Direction.South, z)) && (this.ec.BufferTileInDirectionCheck(intVector3, Direction.East, z) || this.ec.BufferTileInDirectionCheck(intVector3, Direction.West, z)))
						{
							this.ec.CreateCell(15, cornerBuffers.transform, intVector3, cornerBuffers);
						}
					}
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
					j = z2;
				}
				j = x;
			}
			potentialStartingPoints = new List<Cell>(this.halls[0].GetNewTileList());
			for (int x = 0; x < potentialStartingPoints.Count; x = j + 1)
			{
				if (this.ec.GetCellNeighbors(potentialStartingPoints[x].position).Count >= 4)
				{
					potentialStartingPoints.RemoveAt(x);
					x--;
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			int val = this.controlledRNG.Next(0, potentialStartingPoints.Count);
			while (potentialStartingPoints.Count > 0 && base.PotentialPathDirections(potentialStartingPoints[val].position).Count == 0)
			{
				potentialStartingPoints.RemoveAt(val);
				val = this.controlledRNG.Next(0, potentialStartingPoints.Count);
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
			}
			if (potentialStartingPoints.Count > 0)
			{
				bool success = false;
				int x = 0;
				Queue<IntVector2> curPath = new Queue<IntVector2>();
				Cell tileToConnect = null;
				Direction connectDir = Direction.Null;
				while (!success && x < this.ld.maxHallAttempts)
				{
					curPath = base.GetRandomPath(potentialStartingPoints[val].position, this.ld.additionTurnChance, out success, out tileToConnect, out connectDir);
					x++;
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
				}
				if (success)
				{
					foreach (IntVector2 intVector4 in curPath)
					{
						this.ec.CreateCell(this.placeholderTileVal, this.halls[0].transform, intVector4, this.halls[0]);
						if (base.FrameShouldEnd())
						{
							yield return null;
						}
					}
					Queue<IntVector2>.Enumerator enumerator9 = default(Queue<IntVector2>.Enumerator);
					if (tileToConnect != null && tileToConnect.room != this.halls[0] && tileToConnect.room.ContainsDoorPosition(tileToConnect.position))
					{
						RoomController roomController3;
						base.BuildDoorInDirection(tileToConnect.room, tileToConnect.position, connectDir.GetOpposite(), false, out roomController3);
					}
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				curPath = null;
				tileToConnect = null;
			}
			j = i;
		}
		if (cornerBuffers != null)
		{
			base.DestroyRoom(cornerBuffers);
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (StructureBuilder structureBuilder3 in initializedStructures)
		{
			structureBuilder3.PostHallPrep(this, this.controlledRNG);
		}
		yield return null;
		List<Direction> potentailExitDirections = Directions.All();
		int exitCount = this.ld.exitCount;
		for (i = 0; i < exitCount; i = j + 1)
		{
			int num13 = this.controlledRNG.Next(0, potentailExitDirections.Count);
			Direction connectDir = potentailExitDirections[num13];
			potentailExitDirections.RemoveAt(num13);
			bool success = false;
			List<IntVector2> potentialSpawns = new List<IntVector2>();
			IntVector2 intVector5 = connectDir.ToIntVector2();
			int num14 = Mathf.Max(0, (this.levelSize.x - 1) * intVector5.x);
			int val = Mathf.Max(0, (this.levelSize.x - 1) * (intVector5.x + Mathf.Abs(intVector5.z)));
			int z = Mathf.Max(0, (this.levelSize.z - 1) * intVector5.z);
			int x = Mathf.Max(0, (this.levelSize.z - 1) * (intVector5.z + Mathf.Abs(intVector5.x)));
			for (int z2 = num14; z2 <= val; z2 = j + 1)
			{
				for (int z3 = z; z3 <= x; z3 = j + 1)
				{
					IntVector2 travDirInt = connectDir.GetOpposite().ToIntVector2();
					IntVector2 offset = default(IntVector2);
					while (this.ec.ContainsCoordinates(new IntVector2(z2 + offset.x, z3 + offset.z)) && this.ec.cells[z2 + offset.x, z3 + offset.z].Null)
					{
						offset += travDirInt;
						if (base.FrameShouldEnd())
						{
							yield return null;
						}
					}
					if (this.ec.ContainsCoordinates(new IntVector2(z2 + offset.x, z3 + offset.z)))
					{
						IntVector2 intVector6 = new IntVector2(z2 + offset.x, z3 + offset.z);
						if (!this.ec.cells[intVector6.x, intVector6.z].Null)
						{
							Cell cell = this.ec.cells[intVector6.x, intVector6.z];
							if (cell.room.acceptsExits)
							{
								List<Direction> list5 = connectDir.PerpendicularList();
								bool flag = true;
								foreach (Direction direction in list5)
								{
									if (!this.ec.ContainsCoordinates(intVector6 + direction.ToIntVector2()))
									{
										flag = false;
									}
									else if (this.ec.cells[intVector6.x + direction.ToIntVector2().x, intVector6.z + direction.ToIntVector2().z].Null)
									{
										flag = false;
									}
									else if (this.ec.cells[intVector6.x + direction.ToIntVector2().x, intVector6.z + direction.ToIntVector2().z].room != cell.room)
									{
										flag = false;
									}
									else if (this.ec.cells[intVector6.x + direction.ToIntVector2().x, intVector6.z + direction.ToIntVector2().z].locked)
									{
										flag = false;
									}
									else if (this.ec.cells[intVector6.x + direction.ToIntVector2().x, intVector6.z + direction.ToIntVector2().z].HasAnyHardCoverage)
									{
										flag = false;
									}
								}
								if (flag)
								{
									if (base.RoomFits(this.ld.elevatorRoom, null, intVector6 + connectDir.ToIntVector2(), this.ld.elevatorRoom.potentialDoorPositions[0], connectDir.GetOpposite()))
									{
										potentialSpawns.Add(intVector6 + connectDir.ToIntVector2());
									}
									if (cell.room.type != RoomType.Hall)
									{
										success = true;
									}
								}
							}
						}
					}
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
					j = z3;
				}
				j = z2;
			}
			if (potentialSpawns.Count > 0)
			{
				if (success)
				{
					for (int num15 = 0; num15 < potentialSpawns.Count; num15++)
					{
						if (this.ec.CellFromPosition(potentialSpawns[num15] + connectDir.GetOpposite().ToIntVector2()).room.type == RoomType.Hall)
						{
							potentialSpawns.RemoveAt(num15);
							num15--;
						}
					}
				}
				int num16 = this.controlledRNG.Next(0, potentialSpawns.Count);
				base.CreateElevator(potentialSpawns[num16], connectDir.GetOpposite(), this.ld.elevatorPre, this.ld.elevatorRoom, this.ec.elevators.Count == 0);
				if (this.ec.CellFromPosition(potentialSpawns[num16]).room.type != RoomType.Hall)
				{
					this.ec.CellFromPosition(potentialSpawns[num16]).room.acceptsExits = false;
				}
			}
			else
			{
				Debug.LogWarning("No position for the exit on the " + connectDir.ToString() + " side was found!\nReducing total number of exits.");
				i--;
				exitCount = Mathf.Min(exitCount, potentailExitDirections.Count);
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			potentialSpawns = null;
			j = i;
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z; x = j + 1)
			{
				IntVector2 intVector7 = new IntVector2(i, x);
				if (!this.ec.cells[intVector7.x, intVector7.z].Null)
				{
					this.ec.UpdateCell(intVector7);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			j = i;
		}
		foreach (DoorPlacement doorPlacement in this.doorPlacements)
		{
			this.ec.ConnectCells(doorPlacement.position, doorPlacement.dir);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<DoorPlacement>.Enumerator enumerator12 = default(List<DoorPlacement>.Enumerator);
		this.roomSpawnWeightDijkstraMap = new DijkstraMap(this.ec, PathType.Const, int.MaxValue, Array.Empty<Transform>());
		int[] roomCount = new int[this.ld.roomGroup.Length];
		for (int num17 = 0; num17 < roomCount.Length; num17++)
		{
			roomCount[num17] = this.controlledRNG.Next(this.ld.roomGroup[num17].minRooms, this.ld.roomGroup[num17].maxRooms + 1);
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		base.UpdatePotentialSpawnsForRooms(true);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.npcSpawnTile = new Cell[this.ec.npcsToSpawn.Count];
		for (i = 0; i < this.ec.npcsToSpawn.Count; i = j + 1)
		{
			if (this.ec.npcsToSpawn[i].potentialRoomAssets.Length != 0)
			{
				RoomController roomController4 = null;
				WeightedSelection<RoomAsset>[] array10 = this.ec.npcsToSpawn[i].potentialRoomAssets;
				if (this.RandomlyPlaceRoom(WeightedSelection<RoomAsset>.ControlledRandomSelection(array10, this.controlledRNG), true, out roomController4))
				{
					this.standardRooms.Add(roomController4);
					this.ec.npcSpawnTile[i] = roomController4.RandomEntitySafeCellNoGarbage();
				}
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			base.UpdatePotentialSpawnsForRooms(true);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
		}
		foreach (RandomEvent randomEvent4 in events)
		{
			if (randomEvent4.PotentialRoomAssets.Length != 0)
			{
				RoomController roomController5 = null;
				WeightedSelection<RoomAsset>[] array10 = randomEvent4.PotentialRoomAssets;
				if (this.RandomlyPlaceRoom(WeightedSelection<RoomAsset>.ControlledRandomSelection(array10, this.controlledRNG), true, out roomController5))
				{
					this.standardRooms.Add(roomController5);
					randomEvent4.AssignRoom(roomController5);
				}
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			base.UpdatePotentialSpawnsForRooms(true);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator3 = default(List<RandomEvent>.Enumerator);
		for (i = 0; i < this.ld.roomGroup.Length; i = j + 1)
		{
			RoomGroup group = this.ld.roomGroup[i];
			List<WeightedRoomAsset> potentialRoomsList = new List<WeightedRoomAsset>(group.potentialRooms);
			this.previousRoomSpawnPositions.Clear();
			bool flag2 = this.controlledRNG.NextDouble() < (double)group.stickToHallChance;
			base.UpdatePotentialSpawnsForRooms(flag2);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			int x = 0;
			while (x < roomCount[i] && potentialRoomsList.Count > 0)
			{
				WeightedSelection<RoomAsset>[] array10 = potentialRoomsList.ToArray();
				int num18 = WeightedSelection<RoomAsset>.ControlledRandomIndex(array10, this.controlledRNG);
				RoomController roomController6;
				if (!this.RandomlyPlaceRoom(potentialRoomsList[num18].selection, true, out roomController6))
				{
					potentialRoomsList.RemoveAt(num18);
					x--;
				}
				else
				{
					this.standardRooms.Add(roomController6);
					flag2 = this.controlledRNG.NextDouble() < (double)group.stickToHallChance;
					base.UpdatePotentialSpawnsForRooms(flag2);
					if (!potentialRoomsList[num18].selection.keepTextures)
					{
						roomController6.florTex = groupFloorTexture[i];
						roomController6.wallTex = groupWallTexture[i];
						roomController6.ceilTex = groupCeilingTexture[i];
						if (groupLight[i] != null)
						{
							roomController6.lightPre = groupLight[i];
						}
					}
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
				x = j + 1;
			}
			group = null;
			potentialRoomsList = null;
			j = i;
		}
		foreach (RoomController roomController7 in this.standardRooms)
		{
			roomController7.functions.AfterAllRoomsPlaced(this, this.controlledRNG);
		}
		using (List<RoomController>.Enumerator enumerator13 = this.standardRooms.GetEnumerator())
		{
			IL_318B:
			while (enumerator13.MoveNext())
			{
				RoomController room = enumerator13.Current;
				for (i = 0; i < room.forcedDoorPositions.Count; i = j + 1)
				{
					RoomController roomController8;
					IntVector2 intVector8;
					if (base.BuildDoorIfPossible(room.forcedDoorPositions[i], room, false, true, out roomController8, out intVector8))
					{
						room.forcedDoorPositions.RemoveAt(i);
						room.ConnectRooms(roomController8);
						roomController8.RemoveFromDoorPositions(intVector8);
						i--;
					}
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
					j = i;
				}
				while (room.potentialDoorPositions.Count > 0)
				{
					bool success;
					if (this.controlledRNG.NextDouble() >= (double)this.ld.extraDoorChance)
					{
						IL_316E:
						while (room.potentialDoorPositions.Count > 0 && this.controlledRNG.NextDouble() < (double)room.windowChance)
						{
							success = false;
							while (room.potentialDoorPositions.Count > 0 && !success)
							{
								int num19 = this.controlledRNG.Next(0, room.potentialDoorPositions.Count);
								RoomController roomController9;
								IntVector2 intVector9;
								if (base.BuildWindowIfPossible(room.potentialDoorPositions[num19], room, out roomController9, out intVector9))
								{
									success = true;
									roomController9.RemoveFromDoorPositions(intVector9);
								}
								room.potentialDoorPositions.RemoveAt(num19);
								if (base.FrameShouldEnd())
								{
									yield return null;
								}
							}
						}
						room = null;
						goto IL_318B;
					}
					success = false;
					while (room.potentialDoorPositions.Count > 0 && !success)
					{
						int num20 = this.controlledRNG.Next(0, room.potentialDoorPositions.Count);
						RoomController roomController10;
						IntVector2 intVector10;
						if (base.BuildDoorIfPossible(room.potentialDoorPositions[num20], room, false, false, out roomController10, out intVector10))
						{
							success = true;
							room.ConnectRooms(roomController10);
							roomController10.RemoveFromDoorPositions(intVector10);
						}
						room.potentialDoorPositions.RemoveAt(num20);
						if (base.FrameShouldEnd())
						{
							yield return null;
						}
					}
				}
				goto IL_316E;
			}
		}
		List<RoomController>.Enumerator enumerator13 = default(List<RoomController>.Enumerator);
		this.ec.SetTileInstantiation(true);
		this.generateAtlases = true;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.mainHall.GenerateTextureAtlas();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (RoomController roomController11 in this.ec.rooms)
		{
			roomController11.GenerateTextureAtlas();
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z; x = j + 1)
			{
				IntVector2 intVector11 = new IntVector2(i, x);
				if (!this.ec.cells[intVector11.x, intVector11.z].Null)
				{
					this.ec.RefreshCell(intVector11);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			j = i;
		}
		foreach (PosterData posterData in this.postersToBuild)
		{
			this.ec.BuildPoster(posterData.poster, this.ec.CellFromPosition(posterData.position), posterData.direction);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<PosterData>.Enumerator enumerator14 = default(List<PosterData>.Enumerator);
		foreach (RoomController roomController12 in this.ec.rooms)
		{
			roomController12.functions.Build(this, this.controlledRNG);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (DoorPlacement doorPlacement2 in this.doorPlacements)
		{
			base.BuildDoorPlacement(doorPlacement2);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator12 = default(List<DoorPlacement>.Enumerator);
		this.doorPlacements.Clear();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		int structureIndex = 0;
		foreach (StructureBuilder structureBuilder4 in initializedStructures)
		{
			structureBuilder4.Generate(this, this.controlledRNG);
			base.FrameShouldEnd();
			structureIndex++;
			yield return null;
		}
		enumerator5 = default(List<StructureBuilder>.Enumerator);
		this.ec.lightMode = this.ld.lightMode;
		Cell[] openCheck = new Cell[4];
		List<Direction>[] openCheckDirs = new List<Direction>[]
		{
			new List<Direction>(),
			new List<Direction>(),
			new List<Direction>(),
			new List<Direction>()
		};
		openCheckDirs[0].Add(Direction.North);
		openCheckDirs[0].Add(Direction.East);
		openCheckDirs[1].Add(Direction.North);
		openCheckDirs[1].Add(Direction.West);
		openCheckDirs[2].Add(Direction.South);
		openCheckDirs[2].Add(Direction.East);
		openCheckDirs[3].Add(Direction.South);
		openCheckDirs[3].Add(Direction.West);
		List<Direction> currentOpenCheckDirs = new List<Direction>();
		for (i = 0; i < this.levelSize.x - 1; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z - 1; x = j + 1)
			{
				bool flag3 = true;
				bool @null = this.ec.cells[i, x].Null;
				openCheck[0] = this.ec.cells[i, x];
				openCheck[1] = this.ec.cells[i + 1, x];
				openCheck[2] = this.ec.cells[i, x + 1];
				openCheck[3] = this.ec.cells[i + 1, x + 1];
				for (int num21 = 0; num21 < 4; num21++)
				{
					if (openCheck[num21].excludeFromOpen || openCheck[num21].Null != @null)
					{
						flag3 = false;
						break;
					}
					Directions.FillOpenDirectionsFromBin(currentOpenCheckDirs, openCheck[num21].NavBin);
					if (!currentOpenCheckDirs.Contains(openCheckDirs[num21][0]) || !currentOpenCheckDirs.Contains(openCheckDirs[num21][1]))
					{
						flag3 = false;
						break;
					}
				}
				if (flag3)
				{
					foreach (Cell cell2 in openCheck)
					{
						cell2.open = true;
						for (int num22 = 0; num22 < openCheck.Length; num22++)
						{
							if (!cell2.openTiles.Contains(openCheck[num22]) && cell2 != openCheck[num22])
							{
								cell2.openTiles.Add(openCheck[num22]);
							}
						}
					}
					Object.Instantiate<Transform>(this.navQuadPre, this.ec.navMeshTransform).transform.localPosition = new Vector3((float)i * 10f + 10f, 0f, (float)x * 10f + 10f);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			j = i;
		}
		List<OpenTileGroup> openTileGroups = new List<OpenTileGroup>();
		Queue<Cell> openTilesToCheck = new Queue<Cell>();
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z; x = j + 1)
			{
				Cell cell3 = this.ec.cells[i, x];
				if (cell3.open)
				{
					bool flag4 = false;
					foreach (OpenTileGroup openTileGroup in openTileGroups)
					{
						if (cell3.openTileGroup == openTileGroup)
						{
							flag4 = true;
						}
					}
					if (!flag4)
					{
						OpenTileGroup currentGroup = new OpenTileGroup();
						openTileGroups.Add(currentGroup);
						openTilesToCheck.Clear();
						openTilesToCheck.Enqueue(cell3);
						while (openTilesToCheck.Count > 0)
						{
							cell3 = openTilesToCheck.Dequeue();
							cell3.openTileGroup = currentGroup;
							currentGroup.cells.Add(cell3);
							foreach (Cell cell4 in cell3.openTiles)
							{
								if (cell4.openTileGroup != currentGroup && !openTilesToCheck.Contains(cell4))
								{
									openTilesToCheck.Enqueue(cell4);
								}
							}
							if (base.FrameShouldEnd())
							{
								yield return null;
							}
						}
						if (base.FrameShouldEnd())
						{
							yield return null;
						}
						foreach (Cell tileToConnect in currentGroup.cells)
						{
							foreach (Direction direction2 in Directions.OpenDirectionsFromBin(tileToConnect.ConstBin))
							{
								if (this.ec.ContainsCoordinates(tileToConnect.position + direction2.ToIntVector2()) && !this.ec.CellFromPosition(tileToConnect.position + direction2.ToIntVector2()).Null && !currentGroup.cells.Contains(this.ec.CellFromPosition(tileToConnect.position + direction2.ToIntVector2())))
								{
									currentGroup.exits.Add(new OpenGroupExit(tileToConnect, direction2));
								}
								if (base.FrameShouldEnd())
								{
									yield return null;
								}
							}
							List<Direction>.Enumerator enumerator18 = default(List<Direction>.Enumerator);
							tileToConnect = null;
						}
						List<Cell>.Enumerator enumerator17 = default(List<Cell>.Enumerator);
						if (base.FrameShouldEnd())
						{
							yield return null;
						}
						currentGroup = null;
					}
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
		}
		base.BlockTilesToBlock();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		yield return null;
		foreach (RandomEvent randomEvent5 in events)
		{
			randomEvent5.AfterUpdateSetup(this.controlledRNG);
			base.FrameShouldEnd();
			yield return null;
		}
		enumerator3 = default(List<RandomEvent>.Enumerator);
		foreach (StructureBuilder structureBuilder5 in initializedStructures)
		{
			structureBuilder5.PostOpenCalcGenerate(this, this.controlledRNG);
			base.FrameShouldEnd();
			yield return null;
		}
		enumerator5 = default(List<StructureBuilder>.Enumerator);
		if (timeOutEvent != null)
		{
			timeOutEvent.AfterUpdateSetup(this.controlledRNG);
		}
		yield return null;
		for (i = 0; i < 0; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z; x = j + 1)
			{
				if (!this.ec.cells[i, x].Null)
				{
					Cell cell5 = this.ec.cells[i, x];
					if (cell5.room.type == RoomType.Hall)
					{
						RandomSelection<HallBuilder>[] standardHallBuilders = this.ld.standardHallBuilders;
						List<HallBuilder> list6 = RandomSelection<HallBuilder>.ControlledRandomSelection(standardHallBuilders, this.controlledRNG);
						if (list6.Count > 0)
						{
							HallBuilder hallBuilder = Object.Instantiate<HallBuilder>(list6[this.controlledRNG.Next(0, list6.Count)], cell5.room.transform);
							hallBuilder.Build(cell5, this.ec, new Random(this.controlledRNG.Next()));
							Object.Destroy(hallBuilder.gameObject);
							yield return null;
						}
					}
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			j = i;
		}
		CoreGameManager.lightMapPaused = true;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (RoomController room in this.ec.rooms)
		{
			RoomController room;
			if (room.potentialPosters.Count > 0)
			{
				while (room.HasFreeWall && this.controlledRNG.NextDouble() < (double)room.posterChance)
				{
					this.ec.BuildPosterInRoom(room, WeightedSelection<PosterObject>.ControlledRandomSelectionList(WeightedPosterObject.Convert(room.potentialPosters), this.controlledRNG), this.controlledRNG);
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
				}
			}
			room = null;
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		List<Cell> hallLights = new List<Cell>();
		for (i = 0; i < this.levelSize.x; i = j + 1)
		{
			for (int x = 0; x < this.levelSize.z; x = j + 1)
			{
				IntVector2 intVector12 = new IntVector2(i, x);
				if (!this.ec.cells[intVector12.x, intVector12.z].Null)
				{
					Cell tileToConnect = this.ec.cells[intVector12.x, intVector12.z];
					if (tileToConnect.HasSoftFreeWall && tileToConnect.room.acceptsPosters && (double)this.ld.posterChance > this.controlledRNG.NextDouble() * 100.0)
					{
						Direction direction3 = tileToConnect.RandomUncoveredDirection(this.controlledRNG);
						WeightedSelection<PosterObject>[] posters = this.ld.posters;
						PosterObject posterObject = WeightedSelection<PosterObject>.ControlledRandomSelection(posters, this.controlledRNG);
						this.ec.BuildPoster(posterObject, tileToConnect, direction3, this.controlledRNG);
					}
					if (tileToConnect.room.type == RoomType.Hall && tileToConnect.HardCoverageFits(CellCoverage.Up))
					{
						bool success = false;
						foreach (Cell cell6 in hallLights)
						{
							if (!cell6.permanentLight && Mathf.Abs(tileToConnect.position.x - cell6.position.x) + Mathf.Abs(tileToConnect.position.z - cell6.position.z) < this.ld.maxLightDistance && this.ec.NavigableDistance(cell6, tileToConnect, PathType.Const) < this.ld.maxLightDistance)
							{
								success = true;
								break;
							}
							if (base.FrameShouldEnd())
							{
								yield return null;
							}
						}
						List<Cell>.Enumerator enumerator17 = default(List<Cell>.Enumerator);
						if (!success)
						{
							tileToConnect.room.ec.GenerateLight(tileToConnect, this.ld.standardLightColor, this.ld.standardLightStrength);
							hallLights.Add(tileToConnect);
							if (tileToConnect.room.lightPre != null)
							{
								Object.Instantiate<Transform>(tileToConnect.room.lightPre, tileToConnect.TileTransform);
							}
							else
							{
								Object.Instantiate<Transform>(hallLight, tileToConnect.TileTransform);
							}
						}
					}
					tileToConnect = null;
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				j = x;
			}
			j = i;
		}
		this.ec.hallLights = hallLights;
		foreach (RoomController room in this.ec.rooms)
		{
			RoomController room;
			foreach (IntVector2 intVector13 in room.standardLightCells)
			{
				this.ec.GenerateLight(this.ec.CellFromPosition(intVector13), this.ld.standardLightColor, this.ld.standardLightStrength);
				if (room.lightPre != null)
				{
					Object.Instantiate<Transform>(room.lightPre, this.ec.CellFromPosition(intVector13).TileTransform);
				}
				else
				{
					Object.Instantiate<Transform>(hallLight, this.ec.CellFromPosition(intVector13).TileTransform);
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
			}
			List<IntVector2>.Enumerator enumerator19 = default(List<IntVector2>.Enumerator);
			room = null;
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (LightSourceData lightSourceData in this.lightsToGenerate)
		{
			this.ec.GenerateLight(this.ec.CellFromPosition(lightSourceData.position), lightSourceData.color, lightSourceData.strength);
			if (lightSourceData.prefab != null)
			{
				Object.Instantiate<Transform>(lightSourceData.prefab, this.ec.CellFromPosition(lightSourceData.position).TileTransform);
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<LightSourceData>.Enumerator enumerator20 = default(List<LightSourceData>.Enumerator);
		CoreGameManager.lightMapPaused = false;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.BuildNavMesh();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (RoomController roomController13 in this.ec.rooms)
		{
			if (roomController13.type != RoomType.Hall && roomController13.spawnItems && roomController13.category != RoomCategory.Class)
			{
				int num23 = roomController13.maxItemValue;
				if (roomController13.doors.Count <= 1)
				{
					num23 += this.ld.singleEntranceItemVal;
				}
				if (roomController13.roomsFromHall > 0)
				{
					num23 += 10 * (int)Mathf.Pow(2f, (float)(roomController13.roomsFromHall + 1));
				}
				roomController13.maxItemValue = num23;
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (RoomController roomController14 in this.ec.rooms)
		{
			roomController14.functions.AfterRoomValuesCalculated(this, this.controlledRNG);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (RoomController roomController15 in this.ec.rooms)
		{
			foreach (ItemObject itemObject in roomController15.itemList)
			{
				base.PlaceItemInRoom(itemObject, roomController15, new Random());
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		lootTable.SortByValue();
		string text = "High End Loot:\n";
		List<ItemObject> highEndLoot = new List<ItemObject>();
		List<ItemObject> midEndLoot = new List<ItemObject>();
		List<ItemObject> lowEndLoot = new List<ItemObject>();
		int num24 = 0;
		while (lootTable.Count > 0 && num24 < this.ld.highEndCutoff)
		{
			text = text + lootTable[0].nameKey + "\n";
			highEndLoot.Add(lootTable[0]);
			num24 += lootTable[0].value;
			lootTable.RemoveAt(0);
		}
		List<ItemObject> emergencyHighEndLoot = new List<ItemObject>(highEndLoot);
		text += "Mid End Loot:\n";
		while (lootTable.Count > 0 && lootTable.Value() > this.ld.lowEndCutoff)
		{
			text = text + lootTable[0].nameKey + "\n";
			midEndLoot.Add(lootTable[0]);
			lootTable.RemoveAt(0);
		}
		lowEndLoot.AddRange(lootTable);
		text += "Low End Loot:\n";
		foreach (ItemObject itemObject2 in lootTable)
		{
			text = text + itemObject2.nameKey + "\n";
		}
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		foreach (ItemObject itemObject3 in highEndLoot)
		{
			base.PlaceItemInRandomRoom(itemObject3, true, false, itemRng);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<ItemObject>.Enumerator enumerator22 = default(List<ItemObject>.Enumerator);
		foreach (ItemObject itemObject4 in midEndLoot)
		{
			base.PlaceItemInRandomRoom(itemObject4, false, false, itemRng);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator22 = default(List<ItemObject>.Enumerator);
		foreach (ItemObject itemObject5 in lowEndLoot)
		{
			base.PlaceItemInRandomRoom(itemObject5, false, true, itemRng);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator22 = default(List<ItemObject>.Enumerator);
		foreach (RoomController roomController16 in this.ec.rooms)
		{
			while (roomController16.maxItemValue - roomController16.currentItemValue > this.ld.maxAllowedUnusedValue && roomController16.itemSpawnPoints.Count > 0)
			{
				ItemObject itemObject6 = emergencyHighEndLoot[itemRng.Next(0, emergencyHighEndLoot.Count)];
				base.PlaceItemInRoom(itemObject6, roomController16, itemRng);
			}
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (RoomController roomController17 in this.ec.rooms)
		{
			base.FillRoomWithPooledPickups(roomController17, false);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (RoomController roomController18 in this.ec.rooms)
		{
			base.UpdateRoomObjectPosition(roomController18);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.map.UpdateIcons();
		this.ec.SetSpawn(this.ec.elevators[0].transform.position + -this.ec.elevators[0].transform.forward * 10f, this.ec.elevators[0].transform.rotation);
		this.ec.standardDoors = this.standardDoors;
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		float currentTime = this.ld.initialEventGap;
		List<RandomEvent> eventsToQueue = new List<RandomEvent>();
		eventsToQueue.AddRange(events);
		if (!Singleton<CoreGameManager>.Instance.timeLimitChallenge)
		{
			while (eventsToQueue.Count > 0)
			{
				RandomEvent randomEvent6 = eventsToQueue[Random.Range(0, eventsToQueue.Count)];
				currentTime += Random.value * (this.ld.maxEventGap - this.ld.minEventGap) + this.ld.minEventGap;
				this.ec.AddEvent(randomEvent6, currentTime);
				currentTime += randomEvent6.EventTime;
				eventsToQueue.Remove(randomEvent6);
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
			}
		}
		if (timeOutEvent != null && Singleton<CoreGameManager>.Instance.currentMode == Mode.Main)
		{
			if (Singleton<CoreGameManager>.Instance.timeLimitChallenge)
			{
				this.ec.AddEvent(timeOutEvent, 60f);
			}
			else
			{
				this.ec.AddEvent(timeOutEvent, this.ld.timeLimit);
			}
		}
		List<Cell> allTiles = new List<Cell>(this.ec.AllTilesNoGarbage(false, false));
		i = 0;
		while (i < this.ec.npcsToSpawn.Count && allTiles.Count > 0)
		{
			if (this.ec.npcSpawnTile[i] == null)
			{
				List<Cell> potentialNpcSpawns = new List<Cell>();
				foreach (RoomController roomController19 in this.ec.rooms)
				{
					if (this.ec.npcsToSpawn[i].spawnableRooms.Contains(roomController19.category))
					{
						potentialNpcSpawns.AddRange(roomController19.AllEventSafeCellsNoGarbage());
					}
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
				}
				enumerator13 = default(List<RoomController>.Enumerator);
				foreach (RoomController roomController20 in this.halls)
				{
					if (this.ec.npcsToSpawn[i].spawnableRooms.Contains(roomController20.category))
					{
						potentialNpcSpawns.AddRange(roomController20.AllTilesNoGarbage(false, true));
					}
					if (base.FrameShouldEnd())
					{
						yield return null;
					}
				}
				enumerator13 = default(List<RoomController>.Enumerator);
				if (potentialNpcSpawns.Count > 0)
				{
					Cell cell7 = potentialNpcSpawns[this.controlledRNG.Next(0, potentialNpcSpawns.Count)];
					this.ec.npcSpawnTile[i] = cell7;
				}
				else
				{
					Cell cell7 = allTiles[this.controlledRNG.Next(0, allTiles.Count)];
					this.ec.npcSpawnTile[i] = cell7;
				}
				if (base.FrameShouldEnd())
				{
					yield return null;
				}
				potentialNpcSpawns = null;
			}
			j = i;
			i = j + 1;
		}
		foreach (RoomController roomController21 in this.ec.rooms)
		{
			roomController21.functions.OnGenerationFinished();
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		enumerator13 = default(List<RoomController>.Enumerator);
		foreach (StructureBuilder structureBuilder6 in initializedStructures)
		{
			structureBuilder6.OnGenerationFinished(this);
			base.FrameShouldEnd();
			yield return null;
		}
		enumerator5 = default(List<StructureBuilder>.Enumerator);
		foreach (EnvironmentObject environmentObject in this.environmentObjects)
		{
			environmentObject.LoadingFinished();
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
		}
		List<EnvironmentObject>.Enumerator enumerator23 = default(List<EnvironmentObject>.Enumerator);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		this.ec.CullingManager.PrepareOcclusionCalculations();
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		for (i = 0; i < this.ec.CullingManager.TotalChunks; i = j + 1)
		{
			this.ec.CullingManager.CalculateOcclusionCullingForChunk(i);
			if (base.FrameShouldEnd())
			{
				yield return null;
			}
			j = i;
		}
		this.ec.CullingManager.SetActive(true);
		if (base.FrameShouldEnd())
		{
			yield return null;
		}
		yield return null;
		yield return null;
		this.levelInProgress = false;
		this.levelCreated = true;
		if (Singleton<CoreGameManager>.Instance.GetCamera(0) != null)
		{
			Singleton<CoreGameManager>.Instance.GetCamera(0).StopRendering(false);
		}
		sw.Stop();
		Debug.Log("Level generator took " + sw.ElapsedMilliseconds.ToString() + " milliseconds to complete.");
		yield break;
		yield break;
	}
